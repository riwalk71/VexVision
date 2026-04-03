# Train

Train is the training pipeline used to create models for VexVision.

It takes CSV data collected from the robot, organizes it into training examples, trains two neural networks and exports the results as C++ code that can run on the robot.

## Setup

Getting the Train pipeline setup can feel like a long process if you are not familiar with using Python already.

See [SETUP.md](./SETUP.md) for instructions on installation and environment setup.

Once your environment is set up, you should be able to run the following commands from the terminal:

```
python --version
```

Should print `Python 3.12.XX` or something similar.

```
python -c "import numpy, pandas, matplotlib, tensorflow; print('imports ok')"
```

Should print `imports ok`

```
python -c "import tensorflow as tf; print(tf.__version__)"
```

Should print `2.21.0` or something similar.

## Overview

The training pipeline consists of four stages:

1. **Preprocess** – convert raw CSV data into structured training examples  
2. **Train** – train neural networks on that data  
3. **Analyze** – generate visualizations to understand the dataset and results  
4. **Output** – export trained weights to VEX-compatible C++ code  

All of these steps are run using the Makefile (a file that lets you run multiple commands with a single command).

## Quick Start

### 0. Using capture.sh

All of the steps of collecting training/validation data and training based on it can be orchestrated through the `capture.sh` script.

This is done by piping the output from the brain to the capture.sh script using the serial port, like this:

```bash
cat /dev/cu.usbmodem103 | ./capture.sh my_dataset
```

The first run becomes the initial training dataset. The second run is used as validation data.

As you collect more runs, the newest run becomes the validation dataset, and all previous runs are combined into training data.

### 1. Using `make all`

You can use the `make all` command to run the entire pipeline manually from start to finish.

For this to work, it will assume that you have two files already created:

- `Train/rawdata/my_dataset/training.csv`
- `Train/rawdata/my_dataset/validation.csv`

Then run:

```bash
make DATASET=my_dataset all
```

This will preprocess, train, analyze, and output your model. 

Important output files include:

#### Output Weights

```
output/my_dataset/
    horizontal_model_weights.cpp
    proximity_model_weights.cpp
```

These are the weight files that need to be placed into the Evaluate project to run your model.

#### Model Metrics

```
models/my_dataset/
    horizontal_metrics.json
    proximity_metrics.json
    categorized.csv
    ...
```

These files show detailed insight into how well your model was trained, including accuracy numbers, where the model made correct and incorrect predictions, and other information.

The `categorized.csv` file shows every example and how the model classified it.

#### Analytics

Under the folder `analysis/my_dataset` are a large number of graphics visualizing the data that was used to train the model. These include a visualization of the path of the robot during data collection, heatmaps of camera detections and confusion matrices, and other useful visualizations.

## Step-by-step Breakdown

### 1. Preprocess (preprocess.py)

Input:

```
/Train/rawdata/my_dataset/training.csv
/Train/rawdata/my_dataset/validation.csv
```

Output:

```
/Train/data/my_dataset/dataset.npz
/Train/data/my_dataset/labeled.csv
/Train/data/my_dataset/dataset_metadata.json
```

What it does:

- Normalizes robot position (x_degrees, y_degrees)
- Converts positions into categories:
    - Horizontal: left / center / right
    - Proximity: near / mid / far
- Groups rows into per-frame examples
- Converts camera detections into a consistent format that the model can learn from
- Splits into training and validation sets

### 2. Train (train.py)

Two separate models are trained:

1. The Horizontal model
    - Predicts left/right/center

2. Proximity model
    - Predicts near/mid/far

Each model:

- Uses a small neural network
- Trains with early stopping

Output:

```
/Train/models/my_dataset/categorized.csv
/Train/models/my_dataset/horizontal_metrics.json
/Train/models/my_dataset/horizontal_model.keras
/Train/models/my_dataset/horizontal_weights.json
/Train/models/my_dataset/proximity_metrics.json
/Train/models/my_dataset/proximity_model.keras
/Train/models/my_dataset/proximity_weights.json
```

### 3. Analyze (analyze.py)

Generates visualizations to help understand:

- Robot path during collection
- Object size distribution
- Detection coverage
- Category distributions
- Confusion patterns (if predictions are available)

These are saved as`.png` files under `/Train/analysis/my_dataset/*.png`

### 4. Output (export_vex_weights.py)

Converts trained model weights into C++ code:

- Flattens weights and biases
- Generates arrays for each layer
- Builds a DenseNetworkDef

Output:

```
/Train/output/my_dataset/horizontal_model_weights.cpp
/Train/output/my_dataset/proximity_model_weights.cpp
```

These can be directly included in your VEX runtime project.
