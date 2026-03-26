import argparse
import json
from pathlib import Path
from typing import Dict, List, Tuple

import numpy as np
import pandas as pd

FRAME_WIDTH = 320.0
FRAME_HEIGHT = 240.0
EPS = 1e-6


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


def sort_frame_objects(frame_df: pd.DataFrame, sort_method: str) -> pd.DataFrame:
    df = frame_df.copy()
    df["_area"] = df["width"] * df["height"]

    if sort_method == "largest":
        return df.sort_values(["_area", "obj_index"], ascending=[False, True])
    if sort_method == "left_to_right":
        return df.sort_values(["centerX", "obj_index"], ascending=[True, True])
    if sort_method == "confidence":
        return df.sort_values(["score", "_area", "obj_index"], ascending=[False, False, True])

    raise ValueError(f"Unknown sort method: {sort_method}")


def build_example(
    frame_df: pd.DataFrame,
    max_objects: int,
    sort_method: str,
) -> Tuple[np.ndarray, int, int, int, int]:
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

    selected_neuron = int(frame_df["selected_neuron"].iloc[0])
    selected_proximity = int(frame_df["selected_proximity"].iloc[0])
    run_id = int(frame_df["run_id"].iloc[0])
    sample_index = int(frame_df["sample_index"].iloc[0])

    return x, selected_neuron, selected_proximity, run_id, sample_index


def choose_validation_examples_stratified_chunks(
    run_ids: np.ndarray,
    sample_indices: np.ndarray,
    y_horizontal: np.ndarray,
    y_proximity: np.ndarray,
    validation_fraction: float,
    seed: int,
    chunk_size: int,
) -> Tuple[np.ndarray, Dict[str, Dict[str, List[int]]]]:
    """
    Split by contiguous chunks inside each (horizontal, proximity) label combination.

    This fixes the problem where whole-run holdout can exclude entire classes from
    validation, while still keeping adjacent frames together to reduce leakage.
    """
    if chunk_size <= 0:
        raise ValueError("chunk_size must be > 0")

    rng = np.random.default_rng(seed)

    split_df = pd.DataFrame({
        "run_id": run_ids,
        "sample_index": sample_indices,
        "y_horizontal": y_horizontal,
        "y_proximity": y_proximity,
    })

    # Keep contiguous frames together.
    split_df["chunk_id_within_run"] = split_df["sample_index"] // chunk_size

    # Each chunk belongs to exactly one run and one label pair.
    group_cols = ["y_horizontal", "y_proximity"]
    chunk_cols = group_cols + ["run_id", "chunk_id_within_run"]

    chunk_df = (
        split_df[chunk_cols]
        .drop_duplicates()
        .sort_values(chunk_cols)
        .reset_index(drop=True)
    )

    val_chunk_keys = set()
    split_summary: Dict[str, Dict[str, List[int]]] = {}

    for (horiz, prox), sub in chunk_df.groupby(group_cols, sort=True):
        chunk_keys = list(zip(sub["run_id"].tolist(), sub["chunk_id_within_run"].tolist()))
        rng.shuffle(chunk_keys)

        n_chunks = len(chunk_keys)
        n_val = max(1, int(round(n_chunks * validation_fraction)))

        # Never put *all* chunks of a label pair into validation if avoidable.
        if n_chunks > 1:
            n_val = min(n_val, n_chunks - 1)

        chosen_val = sorted(chunk_keys[:n_val])
        for key in chosen_val:
            val_chunk_keys.add(key)

        summary_key = f"h{horiz}_p{prox}"
        split_summary[summary_key] = {
            "val_chunks": [int(chunk_id) for (_, chunk_id) in chosen_val],
            "val_runs": sorted({int(run_id) for (run_id, _) in chosen_val}),
        }

    val_mask = np.array(
        [
            (int(run_id), int(sample_index // chunk_size)) in val_chunk_keys
            for run_id, sample_index in zip(run_ids, sample_indices)
        ],
        dtype=bool,
    )

    # Safety: ensure both splits are non-empty
    if not val_mask.any():
        raise RuntimeError("Validation mask ended up empty")
    if val_mask.all():
        raise RuntimeError("Validation mask selected all examples")

    return val_mask, split_summary


def main() -> None:
    parser = argparse.ArgumentParser(description="Preprocess VEX AI Vision CSV into train/validation arrays.")
    parser.add_argument("input_csv", type=Path, help="Raw CSV exported from the collector")
    parser.add_argument("--output", type=Path, default=Path("dataset.npz"), help="Output .npz dataset file")
    parser.add_argument("--metadata", type=Path, default=Path("dataset_metadata.json"), help="Output metadata JSON file")
    parser.add_argument("--max-objects", type=int, default=5, help="Maximum number of objects to keep per frame")
    parser.add_argument(
        "--sort-method",
        choices=["largest", "left_to_right", "confidence"],
        default="largest",
        help="How to sort objects within each frame before cropping/padding",
    )
    parser.add_argument("--validation-fraction", type=float, default=0.2, help="Fraction of examples/chunks to reserve for validation")
    parser.add_argument("--seed", type=int, default=42, help="Random seed for split")
    parser.add_argument(
        "--split-method",
        choices=["stratified_chunks", "run_holdout"],
        default="stratified_chunks",
        help="How to split train/validation",
    )
    parser.add_argument(
        "--chunk-size",
        type=int,
        default=10,
        help="For stratified_chunks: contiguous sample count per chunk within a run",
    )
    args = parser.parse_args()

    df = pd.read_csv(args.input_csv)

    required = {
        "run_id",
        "sample_index",
        "selected_neuron",
        "selected_proximity",
        "obj_index",
        "obj_count",
        "exists",
        "centerX",
        "centerY",
        "width",
        "height",
    }
    missing = sorted(required - set(df.columns))
    if missing:
        raise ValueError(f"Missing required columns: {missing}")

    grouped = df.groupby(["run_id", "sample_index"], sort=True)

    X_list: List[np.ndarray] = []
    y_horizontal: List[int] = []
    y_proximity: List[int] = []
    run_ids: List[int] = []
    sample_indices: List[int] = []

    for (_, _), frame_df in grouped:
        x, horiz, prox, run_id, sample_index = build_example(frame_df, args.max_objects, args.sort_method)
        X_list.append(x)
        y_horizontal.append(horiz)
        y_proximity.append(prox)
        run_ids.append(run_id)
        sample_indices.append(sample_index)

    X = np.stack(X_list)
    y_horizontal = np.array(y_horizontal, dtype=np.int32)
    y_proximity = np.array(y_proximity, dtype=np.int32)
    run_ids = np.array(run_ids, dtype=np.int32)
    sample_indices = np.array(sample_indices, dtype=np.int32)

    split_summary = {}
    train_runs: List[int] = []
    val_runs: List[int] = []

    if args.split_method == "run_holdout":
        unique_runs = sorted(set(run_ids.tolist()))
        rng = np.random.default_rng(args.seed)
        shuffled = np.array(unique_runs, dtype=np.int32)
        rng.shuffle(shuffled)

        n_val = max(1, int(round(len(shuffled) * args.validation_fraction)))
        val_runs = sorted(shuffled[:n_val].tolist())
        train_runs = sorted(shuffled[n_val:].tolist())
        train_mask = np.isin(run_ids, train_runs)
        val_mask = np.isin(run_ids, val_runs)
    else:
        val_mask, split_summary = choose_validation_examples_stratified_chunks(
            run_ids=run_ids,
            sample_indices=sample_indices,
            y_horizontal=y_horizontal,
            y_proximity=y_proximity,
            validation_fraction=args.validation_fraction,
            seed=args.seed,
            chunk_size=args.chunk_size,
        )
        train_mask = ~val_mask
        train_runs = sorted(np.unique(run_ids[train_mask]).tolist())
        val_runs = sorted(np.unique(run_ids[val_mask]).tolist())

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
        run_id_train=run_ids[train_mask],
        run_id_val=run_ids[val_mask],
        sample_index_train=sample_indices[train_mask],
        sample_index_val=sample_indices[val_mask],
    )

    train_h_counts = np.bincount(y_horizontal[train_mask], minlength=max(y_horizontal.max(), 6) + 1).tolist()
    val_h_counts = np.bincount(y_horizontal[val_mask], minlength=max(y_horizontal.max(), 6) + 1).tolist()
    train_p_counts = np.bincount(y_proximity[train_mask], minlength=max(y_proximity.max(), 2) + 1).tolist()
    val_p_counts = np.bincount(y_proximity[val_mask], minlength=max(y_proximity.max(), 2) + 1).tolist()

    metadata = {
        "input_csv": str(args.input_csv),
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
        "split_method": args.split_method,
        "chunk_size": args.chunk_size if args.split_method == "stratified_chunks" else None,
        "train_runs": train_runs,
        "val_runs": val_runs,
        "num_examples_total": int(X.shape[0]),
        "num_examples_train": int(train_mask.sum()),
        "num_examples_val": int(val_mask.sum()),
        "horizontal_classes": sorted(np.unique(y_horizontal).tolist()),
        "proximity_classes": sorted(np.unique(y_proximity).tolist()),
        "train_horizontal_counts": train_h_counts,
        "val_horizontal_counts": val_h_counts,
        "train_proximity_counts": train_p_counts,
        "val_proximity_counts": val_p_counts,
        "split_summary": split_summary,
        "seed": args.seed,
        "validation_fraction": args.validation_fraction,
    }

    args.metadata.write_text(json.dumps(metadata, indent=2))

    print(f"Wrote dataset to {args.output}")
    print(f"Wrote metadata to {args.metadata}")
    print(f"Input size: {metadata['input_size']}")
    print(f"Split method: {args.split_method}")
    if args.split_method == "stratified_chunks":
        print(f"Chunk size: {args.chunk_size}")
    print(f"Train runs: {train_runs}")
    print(f"Validation runs: {val_runs}")
    print(f"Examples: train={metadata['num_examples_train']}, val={metadata['num_examples_val']}")
    print(f"Train horizontal counts: {train_h_counts}")
    print(f"Val horizontal counts:   {val_h_counts}")
    print(f"Train proximity counts:  {train_p_counts}")
    print(f"Val proximity counts:    {val_p_counts}")


if __name__ == "__main__":
    main()