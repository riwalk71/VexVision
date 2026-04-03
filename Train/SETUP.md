# Setup

This project uses Python and TensorFlow. These must be properly set up on your machine before you can train a model.

## Using the Terminal

VexVision requires you to use the terminal for all of its operations. The terminal is a simple and efficient way to run commands directly on the computer without using a UI.

If you are not familiar with using the terminal, it is best for you to watch some videos to become comfortable with it:


- **Windows:** [Windows PowerShell/Command Line for Beginners](https://www.youtube.com/watch?v=FpRGRLI8Fy8)

- **macOS:** [Absolute BEGINNER Guide to the Mac OS Terminal](https://www.youtube.com/watch?v=aKRYQsKR46I)

- **Linux:** [Linux Terminal Crash Course - For Absolute Beginners](https://www.youtube.com/watch?v=hREnP0HslK8)

## Installing Python

VexVision Train uses Python. You will need to install it before continuing.

### Recommended Version

As of this writing, TensorFlow requires Python versions between 3.10 and 3.13, so you will need to install one of those. The recommended version is Python 3.12

> Important: Using the latest version of Python will NOT work.

### Download Python

Go to the official [Python download page](https://www.python.org/downloads/?utm_source=chatgpt.com).

This page will automatically detect your operating system and give you the correct installer.

### Install Python

Official Installation Guides

Follow the official Python documentation for your operating system:

- **Windows:** [Using Python on Windows](https://docs.python.org/3/using/windows.html?utm_source=chatgpt.com)  
- **macOS:** [Using Python on macOS](https://docs.python.org/3/using/mac.html?utm_source=chatgpt.com)  
- **Linux / Unix:** [Python setup and usage (Unix platforms)](https://docs.python.org/3/using/index.html?utm_source=chatgpt.com)  

These guides walk through installation step-by-step.

### Verify Your Installation

After installing Python, open a terminal and run:

```bash
python3 --version
```

Should see it print something like:

```
Python 3.12.XX
```

On Windows, you may need to use:

```
python --version
```

## Setting Up a Virtual Environment

A virtual environment is a way to keep this project’s Python setup separate from everything else on your computer.

You only need to set this up once.

### Create the Virtual Environment

From the root of the project, run:

```bash
python3 -m venv venv
```

This will create a folder named `venv`.

### Activate the Virtual Environment

You must activate your Python virtual environment every time you open a new terminal.

#### Windows (Command Prompt)

```bash
venv\Scripts\activate
```

#### Windows (PowerShell)

```bash
venv\Scripts\Activate.ps1
```

#### macOS / Linux

```bash
source venv/bin/activate
```

### Confirm it is active

After activating, your terminal should show something like `(venv)` at the beginning of the line. If you see this, the virtual environment is active.

## Installing Dependencies

The Train pipeline uses a large number of **dependencies** (packages of code that are not included with Python by default).

Make sure your virtual environment is active before running these commands.

### Upgrade pip

```
pip install --upgrade pip
```

### Install required packages

```
pip install numpy pandas matplotlib tensorflow
```

## Verify Everything Works

Run the following commands:

```bash
python -c "import numpy, pandas, matplotlib, tensorflow; print('imports ok')"
```

Should print: `imports ok`.

```bash
python -c "import tensorflow as tf; print(tf.__version__)"
```

Should print a TensorFlow version such as: `2.21.0`.

### Important Notes

- Always activate the virtual environment before working on this project
- If something stops working, check that `(venv)` is visible in your terminal