# VexVision
#
# This is free software licensed under the GNU LGPL v2.1.
# You may redistribute and/or modify it under the terms of that license.
#
# See the LICENSE file in the project root for details.
#

import argparse
import json
from pathlib import Path
from typing import Dict, List, Tuple

import numpy as np
import pandas as pd

FRAME_WIDTH = 320.0
FRAME_HEIGHT = 240.0
EPS = 1e-6

# HORIZONTAL_NODE_LEFT_OUTER = 0
# HORIZONTAL_NODE_LEFT_INNER = 1
# HORIZONTAL_NODE_CENTER = 2
# HORIZONTAL_NODE_RIGHT_INNER = 3
# HORIZONTAL_NODE_RIGHT_OUTER = 4

HORIZONTAL_NODE_LEFT_INNER = 0
HORIZONTAL_NODE_CENTER = 1
HORIZONTAL_NODE_RIGHT_INNER = 2

HORIZONTAL_NODE_RANGES_NORM = {
    # HORIZONTAL_NODE_LEFT_OUTER: [-1000.0, -0.50],
    # HORIZONTAL_NODE_LEFT_INNER: [-0.50, -0.16],
    # HORIZONTAL_NODE_CENTER: [-0.16, 0.16],
    # HORIZONTAL_NODE_RIGHT_INNER: [0.16, 0.50],
    # HORIZONTAL_NODE_RIGHT_OUTER: [0.50, 1000.0],

    HORIZONTAL_NODE_LEFT_INNER: [-1000.0, -0.25],
    HORIZONTAL_NODE_CENTER: [-0.25, 0.25],
    HORIZONTAL_NODE_RIGHT_INNER: [0.25, 1000.0],
}

PROXIMITY_FORWARD = 0
PROXIMITY_MID = 1
PROXIMITY_FAR = 2

PROXIMITY_RANGES_NORM = {
    PROXIMITY_FORWARD: [-1000.0, 0.30],
    PROXIMITY_MID: [0.38, 0.72],
    PROXIMITY_FAR: [0.80, 1000.0],
}

DROP_LABEL = -1


def assign_horizontal_label(x_norm: float) -> int:
    for region in HORIZONTAL_NODE_RANGES_NORM:
        low, high = HORIZONTAL_NODE_RANGES_NORM[region]
        if low <= x_norm < high:
            return region
    return DROP_LABEL


def assign_proximity_label(y_norm: float) -> int:
    for region in PROXIMITY_RANGES_NORM:
        low, high = PROXIMITY_RANGES_NORM[region]
        if low <= y_norm < high:
            return region
    return DROP_LABEL


def assign_labels_to_rows(raw_df: pd.DataFrame) -> Tuple[pd.DataFrame, Dict]:
    max_abs_x = float(max(abs(raw_df["x_degrees"].min()), abs(raw_df["x_degrees"].max())))
    if max_abs_x <= 0.0:
        raise ValueError("x_degrees has zero range; cannot create horizontal regions")

    y_max = float(raw_df["y_degrees"].max())
    if y_max <= 0.0:
        raise ValueError("y_degrees has zero positive range; cannot create proximity regions")

    labeled = raw_df.copy()

    labeled["x_norm"] = labeled["x_degrees"] / max_abs_x
    labeled["y_norm"] = labeled["y_degrees"].clip(lower=0.0) / y_max

    labeled["x_category"] = labeled["x_norm"].apply(assign_horizontal_label)
    labeled["y_category"] = labeled["y_norm"].apply(assign_proximity_label)

    kept_mask = (
        (labeled["x_category"] != DROP_LABEL)
        & (labeled["y_category"] != DROP_LABEL)
    )
    result = labeled[kept_mask].copy()

    result["region_id"] = result["x_category"] + result["y_category"] * 3

    bounds = {
        "x_max_abs_degrees": max_abs_x,
        "y_min_degrees": 0.0,
        "y_max_degrees": y_max,
        "horizontal_regions_normalized": HORIZONTAL_NODE_RANGES_NORM,
        "proximity_regions_normalized": PROXIMITY_RANGES_NORM,
    }

    return result, bounds


def sort_frame_objects(frame_df: pd.DataFrame, sort_method: str) -> pd.DataFrame:
    df = frame_df.copy()
    df["_area"] = df["width"] * df["height"]
    df["_bottom"] = df["originY"] + df["height"]

    if sort_method == "largest":
        return df.sort_values(["_area", "obj_index"], ascending=[False, True])
    if sort_method == "left_to_right":
        return df.sort_values(["centerX", "obj_index"], ascending=[True, True])
    if sort_method == "bottom_to_top":
        return df.sort_values(["_bottom", "obj_index"], ascending=[False, True])

    raise ValueError(f"Unknown sort method: {sort_method}")


def compute_object_features(row: pd.Series) -> List[float]:
    width = float(row["width"])
    height = float(row["height"])
    center_x = float(row["centerX"])
    center_y = float(row["centerY"])

    x_centered = (center_x / FRAME_WIDTH) - 0.5
    y_centered = (center_y / FRAME_HEIGHT) - 0.5
    width_norm = width / FRAME_WIDTH
    height_norm = height / FRAME_HEIGHT
    aspect_ratio = width / max(height, EPS)
    area_norm = (width * height) / (FRAME_WIDTH * FRAME_HEIGHT)

    return [
        x_centered,
        y_centered,
        width_norm,
        height_norm,
        aspect_ratio,
        area_norm,
    ]


def build_example(
    frame_df: pd.DataFrame,
    max_objects: int,
    sort_method: str,
) -> Tuple[np.ndarray, int, int, int, int, int]:
    if frame_df["validation"].nunique() != 1:
        sample_index = frame_df["sample_index"].iloc[0]
        raise ValueError(f"sample_index {sample_index} has mixed validation flags")

    objects = frame_df[frame_df["exists"] == 1].copy()
    objects = sort_frame_objects(objects, sort_method)

    feature_blocks: List[float] = []
    masks: List[float] = []

    kept = objects.head(max_objects)

    for _, row in kept.iterrows():
        feature_blocks.extend(compute_object_features(row))
        masks.append(1.0)

    features_per_object = 6
    while len(masks) < max_objects:
        feature_blocks.extend([0.0] * features_per_object)
        masks.append(0.0)

    x = np.array(feature_blocks + masks, dtype=np.float32)

    x_category = int(frame_df["x_category"].iloc[0])
    y_category = int(frame_df["y_category"].iloc[0])
    region_id = int(frame_df["region_id"].iloc[0])
    sample_index = int(frame_df["sample_index"].iloc[0])
    validation = int(frame_df["validation"].iloc[0])

    return x, x_category, y_category, region_id, sample_index, validation


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Preprocess VEX AI Vision CSV into explicit train/validation arrays."
    )
    parser.add_argument("training_csv", type=Path, help="Training CSV exported from the collector")
    parser.add_argument("validation_csv", type=Path, help="Validation CSV exported from the collector")
    parser.add_argument("--labeled-csv", type=Path, default=Path("labeled_samples.csv"), help="Output labeled CSV after physical-region filtering")
    parser.add_argument("--output", type=Path, default=Path("dataset.npz"), help="Output .npz dataset file")
    parser.add_argument("--metadata", type=Path, default=Path("dataset_metadata.json"), help="Output metadata JSON file")
    parser.add_argument("--max-objects", type=int, default=5, help="Maximum number of objects to keep per frame")
    parser.add_argument(
        "--sort-method",
        choices=["largest", "left_to_right", "bottom_to_top"],
        default="left_to_right",
        help="How to sort objects within each frame before cropping/padding",
    )
    args = parser.parse_args()

    training_df = pd.read_csv(args.training_csv)
    validation_df = pd.read_csv(args.validation_csv)

    required = {
        "sample_index",
        "x_degrees",
        "y_degrees",
        "obj_index",
        "obj_count",
        "exists",
        "centerX",
        "centerY",
        "originX",
        "originY",
        "width",
        "height",
    }

    missing_train = sorted(required - set(training_df.columns))
    missing_val = sorted(required - set(validation_df.columns))
    if missing_train or missing_val:
        raise ValueError(
            f"Missing required columns. "
            f"training_csv: {missing_train}, validation_csv: {missing_val}"
        )

    training_df = training_df.copy()
    validation_df = validation_df.copy()

    training_df["validation"] = 0
    validation_df["validation"] = 1

    raw_df = pd.concat([training_df, validation_df], ignore_index=True)

    labeled_df, bounds = assign_labels_to_rows(raw_df)
    if labeled_df.empty:
        raise RuntimeError("All samples were dropped by the physical-region filters")

    grouped = labeled_df.groupby(["sample_index"], sort=True)

    X_list: List[np.ndarray] = []
    y_horizontal: List[int] = []
    y_proximity: List[int] = []
    region_ids: List[int] = []
    sample_indices: List[int] = []
    validation_flags: List[int] = []

    for _, frame_df in grouped:
        x, horiz_group, prox_group, region_id, sample_index, validation_flag = build_example(
            frame_df,
            args.max_objects,
            args.sort_method,
        )
        X_list.append(x)
        y_horizontal.append(horiz_group)
        y_proximity.append(prox_group)
        region_ids.append(region_id)
        sample_indices.append(sample_index)
        validation_flags.append(validation_flag)

    if not X_list:
        raise RuntimeError("No examples remained after grouping and filtering")

    X = np.stack(X_list)
    y_horizontal = np.array(y_horizontal, dtype=np.int32)
    y_proximity = np.array(y_proximity, dtype=np.int32)
    region_ids = np.array(region_ids, dtype=np.int32)
    sample_indices = np.array(sample_indices, dtype=np.int32)
    validation_flags = np.array(validation_flags, dtype=np.int32)

    train_mask = validation_flags == 0
    val_mask = validation_flags == 1

    split_summary = {
        "method": "explicit_training_and_validation_csvs",
    }

    if not train_mask.any():
        raise RuntimeError("Train split is empty")
    if not val_mask.any():
        raise RuntimeError("Validation split is empty")

    np.savez(
        args.output,
        X_train=X[train_mask],
        X_val=X[val_mask],
        y_train_horizontal=y_horizontal[train_mask],
        y_val_horizontal=y_horizontal[val_mask],
        y_train_proximity=y_proximity[train_mask],
        y_val_proximity=y_proximity[val_mask],
        region_id_train=region_ids[train_mask],
        region_id_val=region_ids[val_mask],
        sample_index_train=sample_indices[train_mask],
        sample_index_val=sample_indices[val_mask],
    )

    labeled_df.to_csv(args.labeled_csv, index=False)

    train_h_counts = np.bincount(y_horizontal[train_mask], minlength=5).tolist()
    val_h_counts = np.bincount(y_horizontal[val_mask], minlength=5).tolist()
    train_p_counts = np.bincount(y_proximity[train_mask], minlength=3).tolist()
    val_p_counts = np.bincount(y_proximity[val_mask], minlength=3).tolist()

    unique_sample_count_before_filter = int(raw_df["sample_index"].nunique())
    unique_sample_count_after_filter = int(labeled_df["sample_index"].nunique())
    dropped_unique_samples = unique_sample_count_before_filter - unique_sample_count_after_filter

    train_region_counts = {
        int(r): int(((region_ids == r) & train_mask).sum())
        for r in np.unique(region_ids)
    }
    val_region_counts = {
        int(r): int(((region_ids == r) & val_mask).sum())
        for r in np.unique(region_ids)
    }

    metadata = {
        "training_csv": str(args.training_csv),
        "validation_csv": str(args.validation_csv),
        "frame_width": FRAME_WIDTH,
        "frame_height": FRAME_HEIGHT,
        "max_objects": args.max_objects,
        "sort_method": args.sort_method,
        "features_per_object": [
            "x_centered",
            "y_centered",
            "width_norm",
            "height_norm",
            "aspect_ratio",
            "area_norm",
        ],
        "mask_features": [f"mask_{i}" for i in range(args.max_objects)],
        "input_size": int(X.shape[1]),
        "split_method": "explicit_training_and_validation_csvs",
        "num_examples_total": int(X.shape[0]),
        "num_examples_train": int(train_mask.sum()),
        "num_examples_val": int(val_mask.sum()),
        "total_unique_samples_before_filter": unique_sample_count_before_filter,
        "kept_unique_samples_after_filter": unique_sample_count_after_filter,
        "dropped_unique_samples": dropped_unique_samples,
        "dropped_sample_fraction": float(
            dropped_unique_samples / max(unique_sample_count_before_filter, 1)
        ),
        "horizontal_classes_present": sorted(np.unique(y_horizontal).tolist()),
        "proximity_classes_present": sorted(np.unique(y_proximity).tolist()),
        "train_horizontal_counts": train_h_counts,
        "val_horizontal_counts": val_h_counts,
        "train_proximity_counts": train_p_counts,
        "val_proximity_counts": val_p_counts,
        "train_region_counts": train_region_counts,
        "val_region_counts": val_region_counts,
        "split_summary": split_summary,
        "physical_region_bounds": bounds,
    }

    args.metadata.write_text(json.dumps(metadata, indent=2))

    print(f"Wrote dataset to {args.output}")
    print(f"Wrote metadata to {args.metadata}")
    print(f"Wrote labeled CSV to {args.labeled_csv}")
    print(f"Input size: {metadata['input_size']}")
    print("Split method: explicit_training_and_validation_csvs")
    print(f"Examples: train={metadata['num_examples_train']}, val={metadata['num_examples_val']}")
    print(f"Kept unique samples: {unique_sample_count_after_filter}/{unique_sample_count_before_filter}")
    print(f"Train horizontal counts: {train_h_counts}")
    print(f"Val horizontal counts:   {val_h_counts}")
    print(f"Train proximity counts:  {train_p_counts}")
    print(f"Val proximity counts:    {val_p_counts}")
    print(f"Train region counts:     {train_region_counts}")
    print(f"Val region counts:       {val_region_counts}")


if __name__ == "__main__":
    main()
