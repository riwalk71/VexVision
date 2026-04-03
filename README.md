# VexVision

VexVision is a system that allows a VEX robot to see and react to the world using machine learning.

Instead of writing hard-coded rules like “move toward the biggest object,” VexVision learns from examples.

## What It Does

VexVision allows a robot to:

- Detect objects using the AI Vision sensor  
- Learn what “correct behavior” looks like from training data  
- Make decisions in real time based on what it learned  

## How It Works

VexVision is split into three parts:

### 1. Collect

Run this on the robot to gather training data.

- Moves the robot around the field
- Records what the camera sees
- Records the robot’s position

Output: CSV files of labeled examples

### 2. Train

Run this on your computer.

- Converts collected data into training examples
- Trains two neural networks:
  - Horizontal (left / center / right)
  - Proximity (distance)
- Exports the trained model as C++ code

Output: model weight files

### 3. Evaluate

Run this on the robot.

- Loads the trained model
- Processes camera detections in real time
- Outputs decisions continuously

Output: live behavior on the robot

## Why This Matters

Many robotics teams rely on hard-coded logic like:

- “pick the largest object”
- “if x < 100, turn left”

These approaches break down when:

- Object detections are noisy.
- Detections are inconsistent.
- The environment changes.

VexVision helps to solve this by learning patterns from real data instead of relying on fixed rules.

## Getting Started

1. Collect training data  
   → See `Collect/README.md`

2. Train a model  
   → See `Train/README.md`

3. Run the model on the robot  
   → See `Evaluate/README.md`

## Example Workflow

1. Collect data while pointing at a target  
2. Run the training pipeline  
3. Copy the generated weights into Evaluate  
4. Deploy to the robot  
5. Watch it detect the object in real time.

## Project Structure

- `Collect/` → Data collection on the robot  
- `Train/` → Model training on your computer  
- `Evaluate/` → Real-time model execution on the robot

## Who This Is For

- VEX Robotics teams  
- Students learning machine learning  
- Anyone interested in replacing hard-coded robot logic with learned behavior  

## Summary

VexVision turns robot vision from a rules problem into a learning problem.

Collect data → Train a model → Run it on the robot.

That’s it.