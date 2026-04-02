// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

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