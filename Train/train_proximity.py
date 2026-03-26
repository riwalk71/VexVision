import argparse
import json
from pathlib import Path

import numpy as np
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



def main() -> None:
    parser = argparse.ArgumentParser(description="Train the proximity (near/mid/far) classifier.")
    parser.add_argument("dataset", type=Path, help="dataset.npz created by preprocess.py")
    parser.add_argument("--epochs", type=int, default=50)
    parser.add_argument("--batch-size", type=int, default=32)
    parser.add_argument("--model-out", type=Path, default=Path("proximity_model.keras"))
    parser.add_argument("--weights-out", type=Path, default=Path("proximity_weights.json"))
    parser.add_argument("--metrics-out", type=Path, default=Path("proximity_metrics.json"))
    args = parser.parse_args()

    data = np.load(args.dataset)
    X_train = data["X_train"]
    X_val = data["X_val"]
    y_train = data["y_train_proximity"]
    y_val = data["y_val_proximity"]

    model = build_model(X_train.shape[1])

    callbacks = [
        tf.keras.callbacks.EarlyStopping(monitor="val_accuracy", patience=8, restore_best_weights=True)
    ]

    history = model.fit(
        X_train,
        y_train,
        validation_data=(X_val, y_val),
        epochs=args.epochs,
        batch_size=args.batch_size,
        verbose=2,
        callbacks=callbacks,
    )

    val_loss, val_acc = model.evaluate(X_val, y_val, verbose=0)
    train_loss, train_acc = model.evaluate(X_train, y_train, verbose=0)

    y_pred = np.argmax(model.predict(X_val, verbose=0), axis=1)
    confusion = tf.math.confusion_matrix(y_val, y_pred, num_classes=3).numpy().tolist()

    model.save(args.model_out)
    export_dense_model_weights(model, args.weights_out)

    metrics = {
        "train_loss": float(train_loss),
        "train_accuracy": float(train_acc),
        "val_loss": float(val_loss),
        "val_accuracy": float(val_acc),
        "confusion_matrix": confusion,
        "history": {k: [float(x) for x in v] for k, v in history.history.items()},
    }
    args.metrics_out.write_text(json.dumps(metrics, indent=2))

    print(f"Saved model to {args.model_out}")
    print(f"Saved exported weights to {args.weights_out}")
    print(f"Saved metrics to {args.metrics_out}")
    print(f"Validation accuracy: {val_acc:.4f}")


if __name__ == "__main__":
    main()
