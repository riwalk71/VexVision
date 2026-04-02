// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#pragma once

#include "vex.h"

#include <vector>

enum class SortingMethod {
    LEFT_TO_RIGHT,
    BOTTOM_TO_TOP,
    LARGEST_TO_SMALLEST
};

constexpr float CAMERA_WIDTH_F = 320.0f;
constexpr float CAMERA_HEIGHT_F = 240.0f;
constexpr float EPS = 1e-6f;

constexpr int MAX_OBJECTS = 5;
constexpr int FEATURES_PER_OBJECT = 6;
constexpr int MASK_FEATURES = MAX_OBJECTS;
constexpr int INPUT_SIZE = (MAX_OBJECTS * FEATURES_PER_OBJECT) + MASK_FEATURES;

struct DetectedObject {
    int idx;
    int originX;
    int originY;
    int centerX;
    int centerY;
    int width;
    int height;
    float area;
};

std::vector<DetectedObject> capture_camera_detections(
    vex::aivision& aiVision,
    vex::aivision::colordesc& colorSignature,
    int maxObjectsPerSnapshot,
    SortingMethod sortingMethod
);

std::vector<float> detections_to_input_vector(
    const std::vector<DetectedObject>& detections
);