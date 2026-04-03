# Collect

Collect is the data collection tool for training a VexVision model.

It runs on a VEX Brain and requires an AI Vision Sensor and two rotation sensors. It shows a live debugging UI on the brain screen with the camera output, the robot's position, and how much data has been collected across different positions..

The purpose of this program is to collect camera detections and label them based on the robot's current position relative to the target position (where the robot should drive to). It then exports that labeled data to `stdout` (the terminal) in a format that is ready for training.

## How to Use This Program

The Collect program is written in C++. You should install it on your Vex Brain using the official [VEX VSCode Extension](https://www.vexrobotics.com/vexcode/vscode-extension).

The Collect program has two main modes:

- Calibration
- Data Collection

### 1. Calibration

Calibration determines the boundaries used by the UI to show you where your robot currently is. It does not restrict where you can collect data from once calibration is finished.

You must run calibration before collecting data. To do this, start at the "target position" (where you want to train the robot to go to). Click "Start Calibration" and move the robot backwards, forwards, and side to side.

> **Important:** *Keep the robot facing straight forward! Do not turn the robot to the left or the right. Instead, shift it left and right while keeping it facing forward.*

As you move the robot around, make sure the tracking objects stay in the camera's view. Nothing can be learned if the camera can't see anything!

### 2. Data Collection

After calibration is complete, you can begin collecting data. Start at the target position and press "Start Collecting".

> **Important**: You *must* start at the target position every time you click Start Collecting. This defines the origin (0,0) for all collected samples.

Just like with calibrating, move the robot backwards, forwards, and side to side, but keep the robot pointing forwards!

It's also recommended you keep the robot within the boundaries that you established during calibration.

During collection, the program:

- Takes AI Vision snapshots of the configured target color
- Reads the current X/Y position from the tracking wheels
- Stores samples only when the robot has moved enough to matter
- Prints one CSV row for each detected object at that position.

If no objects are detected, a row is still emitted so the dataset includes negative examples.

When you press "Start Collecting", the program will output a CSV header and then start outputting data to `stdout` (the terminal). When you press "Stop Collecting", it will output "\_\_END\_\_" to indicate the collection round is complete.

## Hardware used

This code currently expects:

- [**AI Vision Sensor**](https://www.vexrobotics.com/276-8659.html) on port 1
- [**X tracking rotation sensor**](https://www.vexrobotics.com/276-6050.html) on port 2
- **Y tracking rotation sensor** on port 3

These are configured in `src/robot_config.cpp`.

### Configured color signatures
The current build includes three colors common to the 2025/2026 PushBack game:

- `REDBLOCK`
- `BLUEBLOCK`
- `GOALORANGE`

The Collect flow in `main.cpp` is currently configured to search for:

- `GOALORANGE`


## UI Behavior

The VEX Brain screen is divided into three sections:

### Camera view

The left side shows a live camera viewport with detected bounding boxes drawn as rectangles. This is the raw data coming from the camera.

### Collection grid

The right side shows a coarse grid of the robot's position space.

It visualizes:

- The robot's approximate location relative to the calibrated area (represented by a green square).
- A relative idea of how many samples have already been collected in each region (represented by the size of the dots in each cell).

This UI makes it easy to see where the program thinks the robot is and whether the dataset is well distributed.

### Buttons

The bottom panel contains two buttons:

- **Start/Stop Calibrating**
- **Start/Stop Collecting**

Collection is locked until calibration has been completed.


## Collection flow

Typical use looks like this:

1. Upload the program to the robot.
2. Start calibration.
3. Move the robot around the full area you want represented in the UI.
4. Stop calibration.
5. Start collection.
6. Move the robot through meaningful examples while the target is visible in different positions and forms.
7. Stop collection.
8. Capture the CSV output from stdout.
9. Use that CSV as training data.

When collection stops, the program prints:

```txt
__END__
```

## CSV format

The program emits this header when collection begins:

```
t_ms,sample_index,x_degrees,y_degrees,obj_index,obj_count,exists,centerX,centerY,width,height,originX,originY
```

### Column meanings

- `t_ms` : The timestamp value from the brain timer in milliseconds
- `sample_index` : The sample number for the collection. This number starts at 0 and increments for each collected sample (multiple detections in the same snapshot share the same sample index).
- `x_degrees` : current X tracker position relative to where the collection started.
- `y_degrees` : current Y tracker position relative to where the collection started.
- `obj_index` : index of the detected object within the snapshot, or -1 if none
- `obj_count` : number of objects in the snapshot
- `exists` : whether the reported object exists
- `centerX, centerY` : detected object center in camera coordinates
- `width, height` : detected object size in camera coordinates
- `originX, originY` : top-left corner of the detected bounding box

If a snapshot contains multiple detections, multiple rows are emitted for the same sample index.

If a snapshot contains no detections, one row is emitted with obj_index = -1 and zeroed camera fields.

## Tips for Good Datasets

A good dataset should include variation.

Try to collect examples with:

- The target centered, left, and right
- The target near and far
- Large detections and small detections
- Split detections or partial detections
- Slightly messy real-world views, not just perfect ones

The goal is not to collect a single ideal image. The goal is to collect all the possible views that the robot will actually see.