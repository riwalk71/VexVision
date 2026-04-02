# VexVision
#
# This is free software licensed under the GNU LGPL v2.1.
# You may redistribute and/or modify it under the terms of that license.
#
# See the LICENSE file in the project root for details.
#

import argparse
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd
from matplotlib.patches import Rectangle


def sort_and_filter_positions(input_df: pd.DataFrame) -> pd.DataFrame:
    df = input_df.copy()

    sort_columns = []
    if "t_ms" in df.columns:
        sort_columns.append("t_ms")
    if "sample_index" in df.columns:
        sort_columns.append("sample_index")

    if sort_columns:
        df = df.sort_values(sort_columns, kind="stable")

    df = df.dropna(subset=["x_degrees", "y_degrees"])

    return df


def build_collection_points(input_df: pd.DataFrame) -> pd.DataFrame:
    """
    Build one row per collection point.

    Output columns include:
      - x_degrees
      - y_degrees
      - obj_count
      - largest_width
      - largest_height
      - largest_area
      - largest_centerX
      - largest_centerY
    """

    df = sort_and_filter_positions(input_df)

    if "sample_index" not in df.columns:
        raise ValueError("CSV must contain sample_index for per-collection aggregation.")

    required_object_columns = {"width", "height", "centerX", "centerY"}
    missing = required_object_columns - set(df.columns)
    if missing:
        raise ValueError(
            f"CSV is missing required object columns: {sorted(missing)}"
        )

    grouped_rows = []

    for sample_index, group in df.groupby("sample_index", sort=False):
        group = group.copy()

        x = group["x_degrees"].iloc[0]
        y = group["y_degrees"].iloc[0]

        detected = group[
            group["width"].notna()
            & group["height"].notna()
            & (group["width"] > 0)
            & (group["height"] > 0)
        ].copy()

        obj_count = len(detected)

        if obj_count > 0:
            detected["area"] = detected["width"] * detected["height"]
            largest = detected.sort_values("area", ascending=False).iloc[0]

            largest_width = largest["width"]
            largest_height = largest["height"]
            largest_area = largest["area"]
            largest_centerX = largest["centerX"]
            largest_centerY = largest["centerY"]
        else:
            largest_width = None
            largest_height = None
            largest_area = None
            largest_centerX = None
            largest_centerY = None

        grouped_rows.append(
            {
                "sample_index": sample_index,
                "x_degrees": x,
                "y_degrees": y,
                "obj_count": obj_count,
                "largest_width": largest_width,
                "largest_height": largest_height,
                "largest_area": largest_area,
                "largest_centerX": largest_centerX,
                "largest_centerY": largest_centerY,
            }
        )

    points_df = pd.DataFrame(grouped_rows)

    sort_columns = []
    if "t_ms" in df.columns:
        time_by_sample = (
            df.groupby("sample_index", sort=False)["t_ms"]
            .first()
            .rename("t_ms")
            .reset_index()
        )
        points_df = points_df.merge(time_by_sample, on="sample_index", how="left")
        sort_columns.append("t_ms")

    sort_columns.append("sample_index")
    points_df = points_df.sort_values(sort_columns, kind="stable").reset_index(drop=True)

    return points_df


def apply_xy_axes(points_df: pd.DataFrame) -> None:
    x = points_df["x_degrees"]
    y = points_df["y_degrees"]

    x_min, x_max = x.min(), x.max()
    y_min, y_max = y.min(), y.max()

    x_pad = (x_max - x_min) * 0.05 or 1
    y_pad = (y_max - y_min) * 0.05 or 1

    plt.xlim(x_min - x_pad, x_max + x_pad)
    plt.ylim(y_min - y_pad, y_max + y_pad)

    plt.gca().invert_yaxis()
    plt.xlabel("X Degrees")
    plt.ylabel("Y Degrees (inverted)")
    plt.grid(True)
    plt.axis("equal")


def save_current_plot(output_file: Path) -> None:
    output_file.parent.mkdir(parents=True, exist_ok=True)
    plt.tight_layout()
    plt.savefig(output_file, dpi=200)
    plt.close()


def plot_path(input_df: pd.DataFrame, output_file: Path) -> None:
    df = sort_and_filter_positions(input_df)

    if "sample_index" in df.columns:
        df = df.drop_duplicates(subset=["sample_index"], keep="first")

    path_df = df[["x_degrees", "y_degrees"]].reset_index(drop=True)

    x = path_df["x_degrees"]
    y = path_df["y_degrees"]

    plt.figure(figsize=(10, 8))
    plt.plot(x, y, marker="o", markersize=3, linewidth=1)

    plt.title("Collection Path")
    apply_xy_axes(path_df)
    save_current_plot(output_file)


def plot_dot_size_by_object_count(points_df: pd.DataFrame, output_file: Path) -> None:
    plt.figure(figsize=(10, 8))

    sizes = 20 + (points_df["obj_count"] * 25)

    plt.scatter(
        points_df["x_degrees"],
        points_df["y_degrees"],
        s=sizes,
        alpha=0.7,
    )

    plt.title("Collection Points Sized by Object Count")
    apply_xy_axes(points_df)
    save_current_plot(output_file)


def plot_color_by_metric(
    points_df: pd.DataFrame,
    metric_column: str,
    title: str,
    colorbar_label: str,
    output_file: Path,
) -> None:
    plot_df = points_df.dropna(subset=[metric_column]).copy()

    plt.figure(figsize=(10, 8))

    scatter = plt.scatter(
        plot_df["x_degrees"],
        plot_df["y_degrees"],
        c=plot_df[metric_column],
        s=40,
        alpha=0.8,
    )

    plt.colorbar(scatter, label=colorbar_label)
    plt.title(title)
    apply_xy_axes(points_df)
    save_current_plot(output_file)


def get_valid_detections(input_df: pd.DataFrame) -> pd.DataFrame:
    required_columns = {"originX", "originY", "width", "height"}
    missing = required_columns - set(input_df.columns)
    if missing:
        raise ValueError(f"CSV is missing required detection columns: {sorted(missing)}")

    df = input_df.copy()

    df = df.dropna(subset=["originX", "originY", "width", "height"])
    df = df[(df["width"] > 0) & (df["height"] > 0)].copy()

    return df


def draw_detection_boxes(
    ax,
    detections: pd.DataFrame,
    facecolor: str = "blue",
    fill_alpha: float = 0.01,
    draw_outline: bool = True,
) -> None:
    if draw_outline:
        for _, row in detections.iterrows():
            rect = Rectangle(
                (row["originX"], row["originY"]),
                row["width"],
                row["height"],
                fill=False,
                linewidth=1,
                alpha=0.25,
            )
            ax.add_patch(rect)

    for _, row in detections.iterrows():
        rect = Rectangle(
            (row["originX"], row["originY"]),
            row["width"],
            row["height"],
            facecolor=facecolor,
            edgecolor="none",
            alpha=fill_alpha,
        )
        ax.add_patch(rect)


def setup_camera_axes(
    ax,
    title: str,
    frame_width: int = 320,
    frame_height: int = 240,
) -> None:
    ax.set_title(title)
    ax.set_xlim(0, frame_width)
    ax.set_ylim(0, frame_height)
    ax.invert_yaxis()
    ax.set_xlabel("Camera X")
    ax.set_ylabel("Camera Y")
    ax.set_aspect("equal")
    ax.grid(True)


def plot_category_box_grid(
    detections_df: pd.DataFrame,
    category_column: str,
    output_file: Path,
    frame_width: int = 320,
    frame_height: int = 240,
) -> None:
    if category_column not in detections_df.columns:
        raise ValueError(f"CSV is missing required category column: {category_column}")

    plot_df = detections_df.dropna(subset=[category_column]).copy()
    categories = sorted(plot_df[category_column].unique())

    if not categories:
        raise ValueError(f"No valid rows found for category column: {category_column}")

    fig, axes = plt.subplots(
        1,
        len(categories),
        figsize=(6 * len(categories), 6),
        squeeze=False,
    )

    axes_row = axes[0]

    for ax, category in zip(axes_row, categories):
        category_df = plot_df[plot_df[category_column] == category]
        draw_detection_boxes(ax, category_df, facecolor="blue", fill_alpha=0.01)
        setup_camera_axes(
            ax,
            title=f"{category_column} = {category}",
            frame_width=frame_width,
            frame_height=frame_height,
        )

    fig.suptitle(f"Camera Detections Grouped by {category_column}", fontsize=14)
    output_file.parent.mkdir(parents=True, exist_ok=True)
    plt.tight_layout()
    plt.savefig(output_file, dpi=200)
    plt.close()


def plot_category_box_grid_2d(
    detections_df: pd.DataFrame,
    x_category_column: str,
    y_category_column: str,
    output_file: Path,
    frame_width: int = 320,
    frame_height: int = 240,
) -> None:
    if x_category_column not in detections_df.columns:
        raise ValueError(f"CSV is missing required category column: {x_category_column}")
    if y_category_column not in detections_df.columns:
        raise ValueError(f"CSV is missing required category column: {y_category_column}")

    plot_df = detections_df.dropna(subset=[x_category_column, y_category_column]).copy()

    x_categories = sorted(plot_df[x_category_column].unique())
    y_categories = sorted(plot_df[y_category_column].unique())

    if not x_categories:
        raise ValueError(f"No valid rows found for category column: {x_category_column}")
    if not y_categories:
        raise ValueError(f"No valid rows found for category column: {y_category_column}")

    fig, axes = plt.subplots(
        len(y_categories),
        len(x_categories),
        figsize=(6 * len(x_categories), 6 * len(y_categories)),
        squeeze=False,
    )

    for row_index, y_category in enumerate(y_categories):
        for col_index, x_category in enumerate(x_categories):
            ax = axes[row_index][col_index]

            cell_df = plot_df[
                (plot_df[x_category_column] == x_category)
                & (plot_df[y_category_column] == y_category)
            ]

            draw_detection_boxes(ax, cell_df, facecolor="blue", fill_alpha=0.01)
            setup_camera_axes(
                ax,
                title=f"x={x_category}, y={y_category}",
                frame_width=frame_width,
                frame_height=frame_height,
            )

    fig.suptitle(
        f"Camera Detections Grouped by {x_category_column} and {y_category_column}",
        fontsize=14,
    )
    output_file.parent.mkdir(parents=True, exist_ok=True)
    plt.tight_layout()
    plt.savefig(output_file, dpi=200)
    plt.close()


def plot_confusion_box_grid(
    detections_df: pd.DataFrame,
    true_column: str,
    predicted_column: str,
    output_file: Path,
    title: str,
    frame_width: int = 320,
    frame_height: int = 240,
    num_classes: int = 3,
) -> None:
    missing = {true_column, predicted_column} - set(detections_df.columns)
    if missing:
        raise ValueError(f"CSV is missing required confusion columns: {sorted(missing)}")

    plot_df = detections_df.dropna(subset=[true_column, predicted_column]).copy()
    plot_df[true_column] = plot_df[true_column].astype(int)
    plot_df[predicted_column] = plot_df[predicted_column].astype(int)

    fig, axes = plt.subplots(
        num_classes,
        num_classes,
        figsize=(6 * num_classes, 6 * num_classes),
        squeeze=False,
    )

    for row_index in range(num_classes):
        for col_index in range(num_classes):
            ax = axes[row_index][col_index]

            cell_df = plot_df[
                (plot_df[true_column] == row_index)
                & (plot_df[predicted_column] == col_index)
            ]

            facecolor = "#2ca02c" if row_index == col_index else "#d62728"
            fill_alpha = 0.01

            draw_detection_boxes(
                ax,
                cell_df,
                facecolor=facecolor,
                fill_alpha=fill_alpha,
            )
            setup_camera_axes(
                ax,
                title=f"true={row_index}, pred={col_index}",
                frame_width=frame_width,
                frame_height=frame_height,
            )

    fig.suptitle(title, fontsize=14)
    output_file.parent.mkdir(parents=True, exist_ok=True)
    plt.tight_layout()
    plt.savefig(output_file, dpi=200)
    plt.close()


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Create graphics analyzing the collected training / validation data"
    )
    parser.add_argument(
        "csv_file",
        help="Path to the input CSV file (for example: labeled.csv or categorized.csv)",
    )
    parser.add_argument(
        "output_dir",
        help="Directory where the output images should be saved",
    )
    args = parser.parse_args()

    csv_file = Path(args.csv_file)
    output_dir = Path(args.output_dir)

    if not csv_file.exists():
        raise FileNotFoundError(f"CSV file not found: {csv_file}")

    df = pd.read_csv(csv_file)

    required_columns = {"x_degrees", "y_degrees"}
    missing = required_columns - set(df.columns)
    if missing:
        raise ValueError(f"CSV is missing required columns: {sorted(missing)}")

    points_df = build_collection_points(df)

    plot_path(df, output_dir / "path.png")

    plot_dot_size_by_object_count(
        points_df,
        output_dir / "points_sized_by_object_count.png",
    )

    plot_color_by_metric(
        points_df,
        metric_column="largest_width",
        title="Collection Points Colored by Largest Object Width",
        colorbar_label="Largest Object Width",
        output_file=output_dir / "points_colored_by_largest_width.png",
    )

    plot_color_by_metric(
        points_df,
        metric_column="largest_area",
        title="Collection Points Colored by Largest Object Area",
        colorbar_label="Largest Object Area",
        output_file=output_dir / "points_colored_by_largest_area.png",
    )

    plot_color_by_metric(
        points_df,
        metric_column="largest_centerX",
        title="Collection Points Colored by Largest Object centerX",
        colorbar_label="Largest Object centerX",
        output_file=output_dir / "points_colored_by_largest_centerX.png",
    )

    plot_color_by_metric(
        points_df,
        metric_column="largest_centerY",
        title="Collection Points Colored by Largest Object centerY",
        colorbar_label="Largest Object centerY",
        output_file=output_dir / "points_colored_by_largest_centerY.png",
    )

    detections_df = get_valid_detections(df)

    plot_category_box_grid(
        detections_df,
        category_column="x_category",
        output_file=output_dir / "camera_boxes_by_x_category.png",
    )

    plot_category_box_grid(
        detections_df,
        category_column="y_category",
        output_file=output_dir / "camera_boxes_by_y_category.png",
    )

    plot_category_box_grid_2d(
        detections_df,
        x_category_column="x_category",
        y_category_column="y_category",
        output_file=output_dir / "camera_boxes_by_x_and_y_category.png",
    )

    if {"true_x_category", "predicted_x_category"}.issubset(df.columns):
        plot_confusion_box_grid(
            detections_df,
            true_column="true_x_category",
            predicted_column="predicted_x_category",
            output_file=output_dir / "camera_boxes_by_horizontal_confusion.png",
            title="Camera Detections by Horizontal Confusion",
            num_classes=3,
        )

    if {"true_y_category", "predicted_y_category"}.issubset(df.columns):
        plot_confusion_box_grid(
            detections_df,
            true_column="true_y_category",
            predicted_column="predicted_y_category",
            output_file=output_dir / "camera_boxes_by_proximity_confusion.png",
            title="Camera Detections by Proximity Confusion",
            num_classes=3,
        )


if __name__ == "__main__":
    main()