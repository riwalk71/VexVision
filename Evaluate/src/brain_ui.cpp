// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#include "brain_ui.h"

#include <cstdio>

using namespace vex;

namespace {
    constexpr int SCREEN_WIDTH = 480;
    constexpr int SCREEN_HEIGHT = 240;

    constexpr int CAMERA_WIDTH = 320;
    constexpr int CAMERA_HEIGHT = 240;

    constexpr int HORIZONTAL_PANEL_HEIGHT = 70;
    constexpr int RIGHT_PANEL_WIDTH = 110;

    constexpr int CAMERA_PANEL_X = 0;
    constexpr int CAMERA_PANEL_Y = 0;
    constexpr int CAMERA_PANEL_WIDTH = SCREEN_WIDTH - RIGHT_PANEL_WIDTH;
    constexpr int CAMERA_PANEL_HEIGHT = SCREEN_HEIGHT - HORIZONTAL_PANEL_HEIGHT;

    constexpr int PROX_PANEL_X = SCREEN_WIDTH - RIGHT_PANEL_WIDTH;
    constexpr int PROX_PANEL_Y = 0;
    constexpr int PROX_PANEL_WIDTH = RIGHT_PANEL_WIDTH;
    constexpr int PROX_PANEL_HEIGHT = SCREEN_HEIGHT - HORIZONTAL_PANEL_HEIGHT;

    constexpr int HORIZ_PANEL_X = 0;
    constexpr int HORIZ_PANEL_Y = SCREEN_HEIGHT - HORIZONTAL_PANEL_HEIGHT;
    constexpr int HORIZ_PANEL_WIDTH = SCREEN_WIDTH;
    constexpr int HORIZ_PANEL_HEIGHT = HORIZONTAL_PANEL_HEIGHT;

    constexpr int CAMERA_MARGIN = 10;
    constexpr int NODE_PANEL_MARGIN = 30;

    constexpr int CAMERA_VIEWPORT_X = CAMERA_PANEL_X + CAMERA_MARGIN;
    constexpr int CAMERA_VIEWPORT_Y = CAMERA_PANEL_Y + CAMERA_MARGIN;
    constexpr int CAMERA_VIEWPORT_WIDTH = CAMERA_PANEL_WIDTH - 2 * CAMERA_MARGIN;
    constexpr int CAMERA_VIEWPORT_HEIGHT = CAMERA_PANEL_HEIGHT - 2 * CAMERA_MARGIN;

    constexpr int MIN_RADIUS = 4;
    constexpr int MAX_RADIUS = 18;

    const vex::color bgColor(0,0,0);
    const vex::color panelBorderColor(80, 80, 80);
    const vex::color axisColor(100, 100, 100);
    const vex::color nodeColor(0, 180, 0);
    const vex::color viewportColor(255, 255, 255);
    const vex::color detectedBoxColor(255, 255, 0);

    int clamp(int v, int lo, int hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }

    float clamp_float(float v, float lo, float hi) {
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
        return (h * CAMERA_VIEWPORT_WIDTH) / CAMERA_HEIGHT;
    }

    int horizontal_node_x(int index, int count) {
        const int left = HORIZ_PANEL_X + NODE_PANEL_MARGIN;
        const int right = HORIZ_PANEL_X + HORIZ_PANEL_WIDTH - NODE_PANEL_MARGIN;

        if (count <= 1) {
            return (left + right) / 2;
        }

        const float t = static_cast<float>(index) / static_cast<float>(count - 1);
        return static_cast<int>(left + t * (right - left));
    }

    int proximity_node_y(int index, int count) {
        const int top = PROX_PANEL_Y + NODE_PANEL_MARGIN;
        const int bottom = PROX_PANEL_Y + PROX_PANEL_HEIGHT - NODE_PANEL_MARGIN;

        if (count <= 1) {
            return (top + bottom) / 2;
        }

        const float t = static_cast<float>(index) / static_cast<float>(count - 1);
        return static_cast<int>(top + t * (bottom - top));
    }

    void draw_panel_frame(brain& brain, int x, int y, int w, int h) {
        brain.Screen.setPenColor(panelBorderColor);
        brain.Screen.setFillColor(bgColor);
        brain.Screen.drawRectangle(x, y, w, h);
    }

    void draw_horizontal_outputs(brain& brain, const std::vector<float>& values) {
        draw_panel_frame(brain, HORIZ_PANEL_X, HORIZ_PANEL_Y, HORIZ_PANEL_WIDTH, HORIZ_PANEL_HEIGHT);

        const int axisY = HORIZ_PANEL_Y + HORIZ_PANEL_HEIGHT / 2;
        brain.Screen.setPenColor(axisColor);
        brain.Screen.drawLine(
            HORIZ_PANEL_X + NODE_PANEL_MARGIN,
            axisY,
            HORIZ_PANEL_X + HORIZ_PANEL_WIDTH - NODE_PANEL_MARGIN, 
            axisY
        );

        for (int i = 0; i < static_cast<int>(values.size()); ++i) {
            const int x = horizontal_node_x(static_cast<int>(values.size()) - i - 1, static_cast<int>(values.size()));
            const int radius = static_cast<int>(MIN_RADIUS + clamp_float(values[i], 0.0f, 1.0f) * (MAX_RADIUS - MIN_RADIUS));

            brain.Screen.setFillColor(nodeColor);
            brain.Screen.setPenColor(white);
            brain.Screen.drawCircle(x, axisY, radius);
        }
    }

    void draw_proximity_outputs(brain& brain, const std::vector<float>& values) {
        draw_panel_frame(brain, PROX_PANEL_X, PROX_PANEL_Y, PROX_PANEL_WIDTH, PROX_PANEL_HEIGHT);

        const int axisX = PROX_PANEL_X + (PROX_PANEL_WIDTH / 2);
        brain.Screen.setPenColor(axisColor);
        brain.Screen.drawLine(
            axisX,
            PROX_PANEL_Y + NODE_PANEL_MARGIN,
            axisX,
            PROX_PANEL_Y + PROX_PANEL_HEIGHT - NODE_PANEL_MARGIN
        );

        for (int i = 0; i < static_cast<int>(values.size()); ++i) {
            const int y = proximity_node_y(i, static_cast<int>(values.size()));
            const int radius = static_cast<int>(MIN_RADIUS + clamp_float(values[i], 0.0f, 1.0f) * (MAX_RADIUS - MIN_RADIUS));

            brain.Screen.setFillColor(nodeColor);
            brain.Screen.setPenColor(white);
            brain.Screen.drawCircle(axisX, y, radius);
        }
    }

    void draw_camera_view(brain& brain, const std::vector<DetectedObject>& detectedObjects) {
        
        draw_panel_frame(brain, CAMERA_PANEL_X, CAMERA_PANEL_Y, CAMERA_PANEL_WIDTH, CAMERA_PANEL_HEIGHT);

        brain.Screen.setPenColor(viewportColor);
        brain.Screen.drawRectangle(CAMERA_VIEWPORT_X, CAMERA_VIEWPORT_Y, CAMERA_VIEWPORT_WIDTH, CAMERA_VIEWPORT_HEIGHT);

        for (int i = 0; i < static_cast<int>(detectedObjects.size()); ++i) {
            const DetectedObject& obj = detectedObjects[i];

            int left = camera_x_to_viewport_x(obj.originX);
            int top = camera_y_to_viewport_y(obj.originY);
            int width = camera_w_to_viewport_w(obj.width);
            int height = camera_h_to_viewport_h(obj.height);

            left = clamp(left, CAMERA_VIEWPORT_X, CAMERA_VIEWPORT_X + CAMERA_VIEWPORT_WIDTH - 1);
            top = clamp(top, CAMERA_VIEWPORT_Y, CAMERA_VIEWPORT_Y + CAMERA_VIEWPORT_HEIGHT - 1);
            width = clamp(width, 1, CAMERA_VIEWPORT_WIDTH - left);
            height = clamp(height, 1, CAMERA_VIEWPORT_HEIGHT - top);

            brain.Screen.setPenColor(detectedBoxColor);
            brain.Screen.drawRectangle(left, top, width, height);
        }
    }
}

void draw_evaluation_screen(
    vex::brain& brain,
    const std::vector<DetectedObject>& detectedObjects,
    const std::vector<float>& horizontalOutputs,
    const std::vector<float>& proximityOutputs
) {
    brain.Screen.clearScreen(bgColor);

    draw_camera_view(brain, detectedObjects);
    draw_proximity_outputs(brain, proximityOutputs);
    draw_horizontal_outputs(brain, horizontalOutputs);
}
