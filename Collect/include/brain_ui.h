#pragma once

#include "vex.h"

#include <string>
#include <vector>

constexpr int BOX_NONE = -1;
constexpr int BOX_COLLECT = 100;

constexpr int BOX_PROX_NEAR = 200;
constexpr int BOX_PROX_MID  = 201;
constexpr int BOX_PROX_FAR  = 202;

constexpr int PROX_NEAR = 0;
constexpr int PROX_MID  = 1;
constexpr int PROX_FAR  = 2;

struct DetectedBox {
    int originX;
    int originY;
    int width;
    int height;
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

void refresh_boxes(int selectedNeuron, int selectedProximity, bool collecting);

void draw_touch_boxes(
    vex::brain& brain,
    bool collecting,
    const std::vector<DetectedBox>& detectedBoxes
);

int get_touched_box(vex::brain& brain, bool collecting);