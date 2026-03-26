#include "brain_ui.h"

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
    constexpr int NODE_PANEL_MARGIN = 40;

    constexpr int CAMERA_VIEWPORT_X = CAMERA_PANEL_X + CAMERA_MARGIN;
    constexpr int CAMERA_VIEWPORT_Y = CAMERA_PANEL_Y + CAMERA_MARGIN;
    constexpr int CAMERA_VIEWPORT_WIDTH = CAMERA_PANEL_WIDTH - 2 * CAMERA_MARGIN;
    constexpr int CAMERA_VIEWPORT_HEIGHT = CAMERA_PANEL_HEIGHT - 2 * CAMERA_MARGIN;

    constexpr int HORIZONTAL_BUTTON_WIDTH = 45;
    constexpr int HORIZONTAL_BUTTON_HEIGHT = 28;

    constexpr int PROX_BUTTON_WIDTH = 88;
    constexpr int PROX_BUTTON_HEIGHT = 28;

    constexpr int COLLECT_BUTTON_WIDTH = 260;
    constexpr int COLLECT_BUTTON_HEIGHT = 42;

    const vex::color bgColor(0, 0, 0);
    const vex::color panelBorderColor(80, 80, 80);
    const vex::color axisColor(100, 100, 100);
    const vex::color darkGreen(0, 150, 0);
    const vex::color darkRed(150, 0, 0);
    const vex::color viewportColor(255, 255, 255);
    const vex::color detectedBoxColor(255, 255, 0);

    constexpr int BOX_COUNT = 7;

    int clamp(int v, int lo, int hi) {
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

    int neuron_button_left(int index) {
        const int centerX = horizontal_node_x(index, BOX_COUNT);
        return centerX - (HORIZONTAL_BUTTON_WIDTH / 2);
    }

    int neuron_button_top() {
        return HORIZ_PANEL_Y + (HORIZ_PANEL_HEIGHT - HORIZONTAL_BUTTON_HEIGHT) / 2;
    }

    int prox_button_left() {
        return PROX_PANEL_X + (PROX_PANEL_WIDTH - PROX_BUTTON_WIDTH) / 2;
    }

    int prox_button_top(int proxIndex) {
        const int centerY = proximity_node_y(proxIndex, 3);
        return centerY - (PROX_BUTTON_HEIGHT / 2);
    }

    int collect_button_left() {
        return CAMERA_VIEWPORT_X + (CAMERA_VIEWPORT_WIDTH - COLLECT_BUTTON_WIDTH) / 2;
    }

    int collect_button_top() {
        return CAMERA_VIEWPORT_Y + (CAMERA_VIEWPORT_HEIGHT - COLLECT_BUTTON_HEIGHT) / 2;
    }

    Button neuronButtons[BOX_COUNT] = {
        Button(neuron_button_left(0), neuron_button_top(), HORIZONTAL_BUTTON_WIDTH, HORIZONTAL_BUTTON_HEIGHT, "0", black),
        Button(neuron_button_left(1), neuron_button_top(), HORIZONTAL_BUTTON_WIDTH, HORIZONTAL_BUTTON_HEIGHT, "1", black),
        Button(neuron_button_left(2), neuron_button_top(), HORIZONTAL_BUTTON_WIDTH, HORIZONTAL_BUTTON_HEIGHT, "2", black),
        Button(neuron_button_left(3), neuron_button_top(), HORIZONTAL_BUTTON_WIDTH, HORIZONTAL_BUTTON_HEIGHT, "3", black),
        Button(neuron_button_left(4), neuron_button_top(), HORIZONTAL_BUTTON_WIDTH, HORIZONTAL_BUTTON_HEIGHT, "4", black),
        Button(neuron_button_left(5), neuron_button_top(), HORIZONTAL_BUTTON_WIDTH, HORIZONTAL_BUTTON_HEIGHT, "5", black),
        Button(neuron_button_left(6), neuron_button_top(), HORIZONTAL_BUTTON_WIDTH, HORIZONTAL_BUTTON_HEIGHT, "6", black),
    };

    Button nearButton(
        prox_button_left(),
        prox_button_top(PROX_NEAR),
        PROX_BUTTON_WIDTH,
        PROX_BUTTON_HEIGHT,
        "near",
        black
    );

    Button midButton(
        prox_button_left(),
        prox_button_top(PROX_MID),
        PROX_BUTTON_WIDTH,
        PROX_BUTTON_HEIGHT,
        "mid",
        black
    );

    Button farButton(
        prox_button_left(),
        prox_button_top(PROX_FAR),
        PROX_BUTTON_WIDTH,
        PROX_BUTTON_HEIGHT,
        "far",
        black
    );

    Button collectButton(
        collect_button_left(),
        collect_button_top(),
        COLLECT_BUTTON_WIDTH,
        COLLECT_BUTTON_HEIGHT,
        "Start Collecting",
        darkGreen
    );

    void draw_camera_view(
        brain& brain,
        bool collecting,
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

        if (!collecting) {
            collectButton.draw(brain);
            return;
        }

        for (int i = 0; i < static_cast<int>(detectedBoxes.size()); ++i) {
            const DetectedBox& obj = detectedBoxes[i];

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

    void draw_horizontal_panel(brain& brain) {
        draw_panel_frame(
            brain,
            HORIZ_PANEL_X,
            HORIZ_PANEL_Y,
            HORIZ_PANEL_WIDTH,
            HORIZ_PANEL_HEIGHT
        );

        const int axisY = HORIZ_PANEL_Y + 36;
        brain.Screen.setPenColor(axisColor);
        brain.Screen.drawLine(
            HORIZ_PANEL_X + 40, 
            axisY, 
            HORIZ_PANEL_X + HORIZ_PANEL_WIDTH - 20, 
            axisY);

        for (int i = 0; i < BOX_COUNT; ++i) {
            neuronButtons[i].draw(brain);
        }
    }

    void draw_proximity_panel(brain& brain) {
        draw_panel_frame(
            brain,
            PROX_PANEL_X,
            PROX_PANEL_Y,
            PROX_PANEL_WIDTH,
            PROX_PANEL_HEIGHT
        );

        const int axisX = PROX_PANEL_X + (PROX_PANEL_WIDTH / 2);
        brain.Screen.setPenColor(axisColor);
        brain.Screen.drawLine(
            axisX, 
            PROX_PANEL_Y + 30, 
            axisX, 
            PROX_PANEL_Y + PROX_PANEL_HEIGHT - 15
        );

        nearButton.draw(brain);
        midButton.draw(brain);
        farButton.draw(brain);
    }

    int touch_box_index(brain& brain, bool collecting) {
        if (!brain.Screen.pressing()) {
            return BOX_NONE;
        }

        const int x = brain.Screen.xPosition();
        const int y = brain.Screen.yPosition();

        for (int i = 0; i < BOX_COUNT; i++) {
            if (neuronButtons[i].contains(x, y)) {
                return i;
            }
        }

        if (nearButton.contains(x, y)) {
            return BOX_PROX_NEAR;
        }

        if (midButton.contains(x, y)) {
            return BOX_PROX_MID;
        }

        if (farButton.contains(x, y)) {
            return BOX_PROX_FAR;
        }

        if (!collecting && collectButton.contains(x, y)) {
            return BOX_COLLECT;
        }

        return BOX_NONE;
    }
}

void refresh_boxes(int selectedNeuron, int selectedProximity, bool collecting) {
    for (int i = 0; i < BOX_COUNT; i++) {
        neuronButtons[i].setFillColor((i == selectedNeuron) ? darkGreen : black);
    }

    nearButton.setFillColor((selectedProximity == PROX_NEAR) ? darkGreen : black);
    midButton.setFillColor((selectedProximity == PROX_MID) ? darkGreen : black);
    farButton.setFillColor((selectedProximity == PROX_FAR) ? darkGreen : black);

    collectButton.setFillColor(collecting ? darkRed : darkGreen);
    collectButton.setText("Start Collecting");
}

void draw_touch_boxes(
    brain& brain,
    bool collecting,
    const std::vector<DetectedBox>& detectedBoxes
) {
    brain.Screen.clearScreen(bgColor);

    draw_camera_view(brain, collecting, detectedBoxes);
    draw_proximity_panel(brain);
    draw_horizontal_panel(brain);
}

int get_touched_box(vex::brain& brain, bool collecting) {
    const int idx = touch_box_index(brain, collecting);
    if (idx < 0) {
        return BOX_NONE;
    }

    while (brain.Screen.pressing()) {
        wait(10, msec);
    }

    return idx;
}