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
from typing import Dict

import numpy as np
import pandas as pd
import tensorflow as tf


def build_model(input_size: int) -> tf.keras.Model:
    model = tf.keras.Sequential([
        tf.keras.layers.Input(shape=(input_size,)),
        tf.keras.layers.Dense(16, activation="relu"),
        tf.keras.layers.Dense(16, activation="relu"),
        tf.keras.layers.Dense(3, activation="softmax"),
    ])
    model.compile(
        optimizer="adam",
        loss=tf.keras.losses.SparseCategoricalCrossentropy(),
        metrics=["accuracy"],
    )
    return model


def export_dense_model_weights(model: tf.keras.Model, output_json: Path) -> None:
    dense_layers = [layer for layer in model.layers if isinstance(layer, tf.keras.layers.Dense)]
    export = {"layers": []}

    for layer in dense_layers:
        weights, biases = layer.get_weights()
        export["layers"].append({
            "units": int(layer.units),
            "activation": layer.activation.__name__,
            "weights": weights.tolist(),
            "biases": biases.tolist(),
        })

    output_json.write_text(json.dumps(export, indent=2))


def train_classifier(
    name: str,
    X_train: np.ndarray,
    X_val: np.ndarray,
    y_train: np.ndarray,
    y_val: np.ndarray,
    model_out: Path,
    weights_out: Path,
    metrics_out: Path,
    epochs: int,
    batch_size: int,
) -> tf.keras.Model:
    model = build_model(X_train.shape[1])

    callbacks = [
        tf.keras.callbacks.EarlyStopping(
            monitor="val_accuracy",
            patience=8,
            restore_best_weights=True,
        )
    ]

    history = model.fit(
        X_train,
        y_train,
        validation_data=(X_val, y_val),
        epochs=epochs,
        batch_size=batch_size,
        verbose=2,
        callbacks=callbacks,
    )

    val_loss, val_acc = model.evaluate(X_val, y_val, verbose=0)
    train_loss, train_acc = model.evaluate(X_train, y_train, verbose=0)

    y_pred = np.argmax(model.predict(X_val, verbose=0), axis=1)
    confusion = tf.math.confusion_matrix(y_val, y_pred, num_classes=3).numpy().tolist()

    model.save(model_out)
    export_dense_model_weights(model, weights_out)

    metrics = {
        "train_loss": float(train_loss),
        "train_accuracy": float(train_acc),
        "val_loss": float(val_loss),
        "val_accuracy": float(val_acc),
        "confusion_matrix": confusion,
        "history": {k: [float(x) for x in v] for k, v in history.history.items()},
    }
    metrics_out.write_text(json.dumps(metrics, indent=2))

    print(f"[{name}] Saved model to {model_out}")
    print(f"[{name}] Saved exported weights to {weights_out}")
    print(f"[{name}] Saved metrics to {metrics_out}")
    print(f"[{name}] Training accuracy: {train_acc:.4f}")
    print(f"[{name}] Validation accuracy: {val_acc:.4f}")

    return model


def build_predictions_by_sample(
    data: np.lib.npyio.NpzFile,
    horizontal_model: tf.keras.Model,
    proximity_model: tf.keras.Model,
) -> pd.DataFrame:
    X_train = data["X_train"]
    X_val = data["X_val"]

    sample_index_train = data["sample_index_train"]
    sample_index_val = data["sample_index_val"]

    y_train_horizontal = data["y_train_horizontal"]
    y_val_horizontal = data["y_val_horizontal"]
    y_train_proximity = data["y_train_proximity"]
    y_val_proximity = data["y_val_proximity"]

    horizontal_pred_train = np.argmax(horizontal_model.predict(X_train, verbose=0), axis=1)
    horizontal_pred_val = np.argmax(horizontal_model.predict(X_val, verbose=0), axis=1)

    proximity_pred_train = np.argmax(proximity_model.predict(X_train, verbose=0), axis=1)
    proximity_pred_val = np.argmax(proximity_model.predict(X_val, verbose=0), axis=1)

    train_df = pd.DataFrame({
        "sample_index": sample_index_train.astype(int),
        "split": "train",
        "true_x_category": y_train_horizontal.astype(int),
        "predicted_x_category": horizontal_pred_train.astype(int),
        "true_y_category": y_train_proximity.astype(int),
        "predicted_y_category": proximity_pred_train.astype(int),
    })

    val_df = pd.DataFrame({
        "sample_index": sample_index_val.astype(int),
        "split": "val",
        "true_x_category": y_val_horizontal.astype(int),
        "predicted_x_category": horizontal_pred_val.astype(int),
        "true_y_category": y_val_proximity.astype(int),
        "predicted_y_category": proximity_pred_val.astype(int),
    })

    predictions_df = pd.concat([train_df, val_df], ignore_index=True)

    if predictions_df["sample_index"].duplicated().any():
        dupes = predictions_df.loc[predictions_df["sample_index"].duplicated(), "sample_index"].tolist()
        raise ValueError(f"Duplicate sample_index values found in prediction table: {dupes[:10]}")

    return predictions_df


def attach_predictions_to_labeled_csv(
    labeled_csv: Path,
    predictions_df: pd.DataFrame,
    output_csv: Path,
) -> None:
    labeled_df = pd.read_csv(labeled_csv)

    if "sample_index" not in labeled_df.columns:
        raise ValueError("labeled CSV must contain a 'sample_index' column")

    merged = labeled_df.merge(predictions_df, on="sample_index", how="left")

    missing_predictions = merged["predicted_x_category"].isna().sum()
    if missing_predictions > 0:
        missing_sample_indices = (
            merged.loc[merged["predicted_x_category"].isna(), "sample_index"]
            .drop_duplicates()
            .tolist()
        )
        raise ValueError(
            "Some labeled rows did not receive predictions. "
            f"Missing sample_index values include: {missing_sample_indices[:10]}"
        )

    int_columns = [
        "true_x_category",
        "predicted_x_category",
        "true_y_category",
        "predicted_y_category",
    ]
    for col in int_columns:
        merged[col] = merged[col].astype(int)

    output_csv.parent.mkdir(parents=True, exist_ok=True)
    merged.to_csv(output_csv, index=False)
    print(f"Wrote predictions CSV to {output_csv}")


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Train horizontal and proximity classifiers, then write a labeled CSV with predicted categories attached."
    )
    parser.add_argument("dataset", type=Path, help="dataset.npz created by preprocess.py")
    parser.add_argument("labeled_csv", type=Path, help="Labeled CSV created by preprocess.py")
    parser.add_argument("--epochs", type=int, default=50)
    parser.add_argument("--batch-size", type=int, default=32)

    parser.add_argument("--horizontal-model-out", type=Path, default=Path("horizontal_model.keras"))
    parser.add_argument("--horizontal-weights-out", type=Path, default=Path("horizontal_weights.json"))
    parser.add_argument("--horizontal-metrics-out", type=Path, default=Path("horizontal_metrics.json"))

    parser.add_argument("--proximity-model-out", type=Path, default=Path("proximity_model.keras"))
    parser.add_argument("--proximity-weights-out", type=Path, default=Path("proximity_weights.json"))
    parser.add_argument("--proximity-metrics-out", type=Path, default=Path("proximity_metrics.json"))

    parser.add_argument(
        "--predictions-csv-out",
        type=Path,
        default=Path("labeled_with_predictions.csv"),
        help="Output CSV containing all labeled rows plus true/predicted x/y categories",
    )

    args = parser.parse_args()

    data = np.load(args.dataset)

    required_keys = {
        "X_train",
        "X_val",
        "y_train_horizontal",
        "y_val_horizontal",
        "y_train_proximity",
        "y_val_proximity",
        "sample_index_train",
        "sample_index_val",
    }
    missing = sorted(required_keys - set(data.files))
    if missing:
        raise ValueError(
            f"dataset.npz is missing required arrays: {missing}. "
            f"Available keys: {list(data.files)}"
        )

    X_train = data["X_train"]
    X_val = data["X_val"]

    horizontal_model = train_classifier(
        name="horizontal",
        X_train=X_train,
        X_val=X_val,
        y_train=data["y_train_horizontal"],
        y_val=data["y_val_horizontal"],
        model_out=args.horizontal_model_out,
        weights_out=args.horizontal_weights_out,
        metrics_out=args.horizontal_metrics_out,
        epochs=args.epochs,
        batch_size=args.batch_size,
    )

    proximity_model = train_classifier(
        name="proximity",
        X_train=X_train,
        X_val=X_val,
        y_train=data["y_train_proximity"],
        y_val=data["y_val_proximity"],
        model_out=args.proximity_model_out,
        weights_out=args.proximity_weights_out,
        metrics_out=args.proximity_metrics_out,
        epochs=args.epochs,
        batch_size=args.batch_size,
    )

    predictions_df = build_predictions_by_sample(
        data=data,
        horizontal_model=horizontal_model,
        proximity_model=proximity_model,
    )

    attach_predictions_to_labeled_csv(
        labeled_csv=args.labeled_csv,
        predictions_df=predictions_df,
        output_csv=args.predictions_csv_out,
    )


if __name__ == "__main__":
    main()
