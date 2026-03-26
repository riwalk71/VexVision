#pragma once

#include "camera_detections.h"
#include "vex.h"

#include <vector>

void draw_evaluation_screen(
    vex::brain& brain,
    const std::vector<DetectedObject>& detectedObjects,
    const std::vector<float>& horizontalOutputs,
    const std::vector<float>& proximityOutputs
);