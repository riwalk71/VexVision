// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#include "brain_ui.h"

#include <cmath>

using namespace vex;

Button::Button(
    int x,
    int y,
    int width,
    int height,
    const std::string& text,
    const vex::color& fillColor
)
    : m_x(x),
      m_y(y),
      m_width(width),
      m_height(height),
      m_text(text),
      m_fillColor(fillColor) {}

void Button::setText(const std::string& text) {
    m_text = text;
}

void Button::setFillColor(const vex::color& fillColor) {
    m_fillColor = fillColor;
}

void Button::draw(vex::brain& brain) const {
    brain.Screen.setPenColor(white);
    brain.Screen.setFillColor(m_fillColor);
    brain.Screen.drawRectangle(m_x, m_y, m_width, m_height);

    if (!m_text.empty()) {
        const int approxTextWidth = static_cast<int>(m_text.size()) * 10;
        int textX = m_x + (m_width - approxTextWidth) / 2;
        int textY = m_y + (m_height / 2) + 6;

        if (textX < m_x + 2) {
            textX = m_x + 2;
        }

        brain.Screen.setPenColor(white);
        brain.Screen.printAt(textX, textY, false, "%s", m_text.c_str());
    }
}

bool Button::contains(int pressX, int pressY) const {
    return pressX >= m_x &&
           pressX < (m_x + m_width) &&
           pressY >= m_y &&
           pressY < (m_y + m_height);
}

namespace {
    constexpr int SCREEN_WIDTH = 480;
    constexpr int SCREEN_HEIGHT = 240;

    constexpr int TOP_HEIGHT = 170;
    constexpr int BOTTOM_HEIGHT = 70;

    constexpr int LEFT_PANEL_WIDTH = 310;
    constexpr int RIGHT_PANEL_WIDTH = 170;

    constexpr int CAMERA_WIDTH = 320;
    constexpr int CAMERA_HEIGHT = 240;

    constexpr int PANEL_MARGIN = 10;
    constexpr int GRID_PANEL_MARGIN = 8;

    constexpr int CAMERA_PANEL_X = 0;
    constexpr int CAMERA_PANEL_Y = 0;
    constexpr int CAMERA_PANEL_WIDTH = LEFT_PANEL_WIDTH;
    constexpr int CAMERA_PANEL_HEIGHT = TOP_HEIGHT;

    constexpr int GRID_PANEL_X = LEFT_PANEL_WIDTH;
    constexpr int GRID_PANEL_Y = 0;
    constexpr int GRID_PANEL_WIDTH = RIGHT_PANEL_WIDTH;
    constexpr int GRID_PANEL_HEIGHT = TOP_HEIGHT;

    constexpr int BOTTOM_PANEL_X = 0;
    constexpr int BOTTOM_PANEL_Y = TOP_HEIGHT;
    constexpr int BOTTOM_PANEL_WIDTH = SCREEN_WIDTH;
    constexpr int BOTTOM_PANEL_HEIGHT = BOTTOM_HEIGHT;

    constexpr int CAMERA_VIEWPORT_X = CAMERA_PANEL_X + PANEL_MARGIN;
    constexpr int CAMERA_VIEWPORT_Y = CAMERA_PANEL_Y + PANEL_MARGIN;
    constexpr int CAMERA_VIEWPORT_WIDTH = CAMERA_PANEL_WIDTH - 2 * PANEL_MARGIN;
    constexpr int CAMERA_VIEWPORT_HEIGHT = CAMERA_PANEL_HEIGHT - 2 * PANEL_MARGIN;

    constexpr int GRID_X = GRID_PANEL_X + GRID_PANEL_MARGIN;
    constexpr int GRID_Y = GRID_PANEL_Y + GRID_PANEL_MARGIN;
    constexpr int GRID_COLS = 11;
    constexpr int GRID_ROWS = 11;
    constexpr int GRID_CELL_SIZE = 14;
    constexpr int GRID_MIDDLE_COL = 5;
    constexpr int GRID_MIDDLE_ROW = 5;

    constexpr int DESIRED_SAMPLES_PER_GRID = 7;
    constexpr int MIN_GRID_CIRCLE_SIZE = 2;
    constexpr int MAX_GRID_CIRCLE_SIZE = 7;

    constexpr int BUTTON_WIDTH = 180;
    constexpr int BUTTON_HEIGHT = 42;
    constexpr int BUTTON_GAP = 20;

    const vex::color bgColor(0, 0, 0);
    const vex::color panelBorderColor(80, 80, 80);
    const vex::color viewportColor(255, 255, 255);
    const vex::color detectedBoxColor(255, 255, 0);
    const vex::color darkGreen(0, 150, 0);
    const vex::color darkRed(150, 0, 0);
    const vex::color darkBlue(0, 80, 160);
    const vex::color darkGray(70, 70, 70);
    const vex::color gridLineColor(40, 40, 40);
    const vex::color circleOutlineColor(255, 255, 255);

    int clamp(int v, int lo, int hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }

    double clamp_double(double v, double lo, double hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }

    int camera_x_to_viewport_x(int x) {
        return CAMERA_VIEWPORT_X + (x * CAMERA_VIEWPORT_WIDTH) / CAMERA_WIDTH;
    }

    int camera_y_to_viewport_y(int y) {
        return CAMERA_VIEWPORT_Y + (y * CAMERA_VIEWPORT_HEIGHT) / CAMERA_HEIGHT;
    }

    int camera_w_to_viewport_w(int w) {
        return (w * CAMERA_VIEWPORT_WIDTH) / CAMERA_WIDTH;
    }

    int camera_h_to_viewport_h(int h) {
        return (h * CAMERA_VIEWPORT_HEIGHT) / CAMERA_HEIGHT;
    }

    void draw_panel_frame(brain& brain, int x, int y, int w, int h) {
        brain.Screen.setPenColor(panelBorderColor);
        brain.Screen.setFillColor(bgColor);
        brain.Screen.drawRectangle(x, y, w, h);
    }

    int buttons_top() {
        return BOTTOM_PANEL_Y + (BOTTOM_PANEL_HEIGHT - BUTTON_HEIGHT) / 2;
    }

    int calibrate_button_left() {
        const int totalWidth = (BUTTON_WIDTH * 2) + BUTTON_GAP;
        return BOTTOM_PANEL_X + (BOTTOM_PANEL_WIDTH - totalWidth) / 2;
    }

    int collect_button_left() {
        return calibrate_button_left() + BUTTON_WIDTH + BUTTON_GAP;
    }

    Button calibrateButton(
        calibrate_button_left(),
        buttons_top(),
        BUTTON_WIDTH,
        BUTTON_HEIGHT,
        "Start Calibration",
        darkBlue
    );

    Button collectButton(
        collect_button_left(),
        buttons_top(),
        BUTTON_WIDTH,
        BUTTON_HEIGHT,
        "Collect Locked",
        darkGray
    );

    int bucket_index_for_value(double value, double minValue, double maxValue, int bucketCount) {
        const double range = maxValue - minValue;
        if (range <= 0.0) {
            return 0;
        }

        double t = (value - minValue) / range;
        t = clamp_double(t, 0.0, 0.999999);
        return static_cast<int>(t * bucketCount);
    }

    void draw_camera_view(
        brain& brain,
        const std::vector<DetectedBox>& detectedBoxes
    ) {
        draw_panel_frame(
            brain,
            CAMERA_PANEL_X,
            CAMERA_PANEL_Y,
            CAMERA_PANEL_WIDTH,
            CAMERA_PANEL_HEIGHT
        );

        brain.Screen.setPenColor(viewportColor);
        brain.Screen.drawRectangle(
            CAMERA_VIEWPORT_X,
            CAMERA_VIEWPORT_Y,
            CAMERA_VIEWPORT_WIDTH,
            CAMERA_VIEWPORT_HEIGHT
        );

        for (int i = 0; i < static_cast<int>(detectedBoxes.size()); ++i) {
            const DetectedBox& obj = detectedBoxes[i];

            int left = camera_x_to_viewport_x(obj.originX);
            int top = camera_y_to_viewport_y(obj.originY);
            int width = camera_w_to_viewport_w(obj.width);
            int height = camera_h_to_viewport_h(obj.height);

            left = clamp(left, CAMERA_VIEWPORT_X, CAMERA_VIEWPORT_X + CAMERA_VIEWPORT_WIDTH - 1);
            top = clamp(top, CAMERA_VIEWPORT_Y, CAMERA_VIEWPORT_Y + CAMERA_VIEWPORT_HEIGHT - 1);
            width = clamp(width, 1, CAMERA_VIEWPORT_X + CAMERA_VIEWPORT_WIDTH - left);
            height = clamp(height, 1, CAMERA_VIEWPORT_Y + CAMERA_VIEWPORT_HEIGHT - top);

            brain.Screen.setPenColor(detectedBoxColor);
            brain.Screen.drawRectangle(left, top, width, height);
        }
    }

    void draw_collection_grid(
        brain& brain,
        bool calibrating,
        bool calibrated,
        const std::vector<PoseSample>& collectedSamples,
        double currentXDegrees,
        double currentYDegrees,
        double xExtents,
        double yExtents
    ) {
        draw_panel_frame(
            brain,
            GRID_PANEL_X,
            GRID_PANEL_Y,
            GRID_PANEL_WIDTH,
            GRID_PANEL_HEIGHT
        );

        if (!calibrating && !calibrated) {
            return;
        }

        const double minX = -xExtents;
        const double maxX = xExtents;
        const double minY = 0.0;
        const double maxY = yExtents;

        int cellCounts[GRID_ROWS][GRID_COLS] = {};

        for (int i = 0; i < static_cast<int>(collectedSamples.size()); ++i) {
            const PoseSample& s = collectedSamples[i];
            const int col = bucket_index_for_value(s.xDegrees, minX, maxX, GRID_COLS);
            const int row = bucket_index_for_value(s.yDegrees, minY, maxY, GRID_ROWS);

            if (row >= 0 && row < GRID_ROWS && col >= 0 && col < GRID_COLS) {
                cellCounts[row][col]++;
            }
        }

        int robotCol = bucket_index_for_value(currentXDegrees, minX, maxX, GRID_COLS);
        int robotRow = bucket_index_for_value(currentYDegrees, minY, maxY, GRID_ROWS);

        for (int row = 0; row < GRID_ROWS; ++row) {
            for (int col = 0; col < GRID_COLS; ++col) {
                const int cellX = GRID_X + col * GRID_CELL_SIZE;
                const int cellY = GRID_Y + row * GRID_CELL_SIZE;

                vex::color cellColor = bgColor;

                if(col == GRID_MIDDLE_COL || row == GRID_MIDDLE_ROW) {
                    cellColor = vex::color(25, 25, 25);
                }

                if (row == robotRow && col == robotCol) {
                    cellColor = darkGreen;
                } else if (std::abs(row - robotRow) + std::abs(col - robotCol) <= 1) {
                    cellColor = vex::color(0, 90, 0);
                } else if (
                    std::abs(row - robotRow) + std::abs(col - robotCol) == 2 &&
                    std::abs(row - robotRow) > 0 &&
                    std::abs(col - robotCol) > 0
                ) {
                    cellColor = vex::color(0, 50, 0);
                }

                brain.Screen.setPenColor(gridLineColor);
                brain.Screen.setFillColor(cellColor);
                brain.Screen.drawRectangle(cellX, cellY, GRID_CELL_SIZE, GRID_CELL_SIZE);

                const int centerX = cellX + (GRID_CELL_SIZE / 2);
                const int centerY = cellY + (GRID_CELL_SIZE / 2);
                const int count = cellCounts[row][col];

                if (count > 0) {
                    const int capped = (count > DESIRED_SAMPLES_PER_GRID) ? DESIRED_SAMPLES_PER_GRID : count;
                    const int range = MAX_GRID_CIRCLE_SIZE - MIN_GRID_CIRCLE_SIZE;
                    const int diameter = MIN_GRID_CIRCLE_SIZE + (capped * range) / DESIRED_SAMPLES_PER_GRID;
                    const int radius = diameter / 2;

                    brain.Screen.setPenColor(circleOutlineColor);
                    brain.Screen.setFillColor(cellColor);
                    brain.Screen.drawCircle(centerX, centerY, radius);
                } else {
                    brain.Screen.setPenColor(circleOutlineColor);
                    brain.Screen.drawLine(centerX, centerY, centerX, centerY);
                }
            }
        }
    }

    void draw_bottom_panel(brain& brain) {
        draw_panel_frame(
            brain,
            BOTTOM_PANEL_X,
            BOTTOM_PANEL_Y,
            BOTTOM_PANEL_WIDTH,
            BOTTOM_PANEL_HEIGHT
        );

        calibrateButton.draw(brain);
        collectButton.draw(brain);
    }

    int touch_box_index(brain& brain) {
        if (!brain.Screen.pressing()) {
            return BOX_NONE;
        }

        const int x = brain.Screen.xPosition();
        const int y = brain.Screen.yPosition();

        if (calibrateButton.contains(x, y)) {
            return BOX_CALIBRATE;
        }

        if (collectButton.contains(x, y)) {
            return BOX_COLLECT;
        }

        return BOX_NONE;
    }
}

void refresh_ui(bool calibrating, bool calibrated, bool collecting) {
    if (calibrated) {
        calibrateButton.setFillColor(darkGray);
        calibrateButton.setText("Calibrated");
    } else if (calibrating) {
        calibrateButton.setFillColor(darkRed);
        calibrateButton.setText("Stop Calibrating");
    } else {
        calibrateButton.setFillColor(darkBlue);
        calibrateButton.setText("Start Calibrating");
    }

    if (!calibrated) {
        collectButton.setFillColor(darkGray);
        collectButton.setText("Collect Locked");
    } else if (collecting) {
        collectButton.setFillColor(darkRed);
        collectButton.setText("Stop Collecting");
    } else {
        collectButton.setFillColor(darkGreen);
        collectButton.setText("Start Collecting");
    }
}

void draw_touch_boxes(
    vex::brain& brain,
    bool calibrating,
    bool calibrated,
    bool collecting,
    const std::vector<DetectedBox>& detectedBoxes,
    const std::vector<PoseSample>& collectedSamples,
    double currentXDegrees,
    double currentYDegrees,
    double xExtents,
    double yExtents
) {
    brain.Screen.clearScreen(bgColor);

    draw_camera_view(brain, detectedBoxes);
    draw_collection_grid(
        brain,
        calibrating,
        calibrated,
        collectedSamples,
        currentXDegrees,
        currentYDegrees,
        xExtents,
        yExtents
    );
    draw_bottom_panel(brain);
}

int get_touched_box(vex::brain& brain) {
    const int idx = touch_box_index(brain);
    if (idx < 0) {
        return BOX_NONE;
    }

    while (brain.Screen.pressing()) {
        wait(10, msec);
    }

    return idx;
}