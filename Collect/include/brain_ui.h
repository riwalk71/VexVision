// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#pragma once

#include "vex.h"

#include <string>
#include <vector>

constexpr int BOX_NONE = 0;
constexpr int BOX_CALIBRATE = 1;
constexpr int BOX_COLLECT = 2;

struct DetectedBox {
    int originX;
    int originY;
    int width;
    int height;
};

struct PoseSample {
    double xDegrees;
    double yDegrees;
};

class Button {
  private:
    int m_x;
    int m_y;
    int m_width;
    int m_height;
    std::string m_text;
    vex::color m_fillColor;

  public:
    Button(
        int x,
        int y,
        int width,
        int height,
        const std::string& text = "",
        const vex::color& fillColor = vex::black
    );

    void setText(const std::string& text);
    void setFillColor(const vex::color& fillColor);

    void draw(vex::brain& brain) const;
    bool contains(int pressX, int pressY) const;
};

void refresh_ui(bool calibrating, bool calibrated, bool collecting);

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
);

int get_touched_box(vex::brain& brain);