// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#include "camera_detections.h"

#include <algorithm>

std::vector<DetectedObject> capture_camera_detections(
    vex::aivision& aiVision,
    vex::aivision::colordesc& colorSignature,
    int maxObjectsPerSnapshot,
    SortingMethod sortingMethod
) {
    aiVision.takeSnapshot(colorSignature, maxObjectsPerSnapshot);

    std::vector<DetectedObject> result;
    result.reserve(aiVision.objectCount);
    
    for (int i = 0; i < aiVision.objectCount; ++i) {

        const auto& obj = aiVision.objects[i];
        if (!obj.exists) {
            continue;
        }

        DetectedObject detected;
        detected.idx = i;
        detected.originX = obj.originX;
        detected.originY = obj.originY;
        detected.centerX = obj.centerX;
        detected.centerY = obj.centerY;
        detected.width = obj.width;
        detected.height = obj.height;
        detected.area = static_cast<float>(obj.width * obj.height);

        result.push_back(detected);
    }

    std::sort(result.begin(), result.end(), [sortingMethod](const DetectedObject& a, const DetectedObject& b) {
        switch (sortingMethod) {
            case SortingMethod::LEFT_TO_RIGHT:
                if (a.centerX != b.centerX) {
                    return a.centerX < b.centerX;
                }
                break;
            case SortingMethod::BOTTOM_TO_TOP:
                if (a.originY + a.height != b.originY + b.height) {
                    return a.originY + a.height > b.originY + b.height;
                }
                break;
            case SortingMethod::LARGEST_TO_SMALLEST:
                if (a.area != b.area) {
                    return a.area > b.area;
                }
                break;
        }
        return a.idx < b.idx;
    });

    return result;
}

std::vector<float> detections_to_input_vector(
    const std::vector<DetectedObject>& detections
) {
    int keptObjectCount = std::min(static_cast<int>(detections.size()), MAX_OBJECTS);

    std::vector<float> masks;
    std::vector<float> result;

    masks.reserve(MAX_OBJECTS);
    result.reserve(INPUT_SIZE);

    for (int i = 0; i < keptObjectCount; ++i) {

        const DetectedObject& obj = detections[i];
        
        const float width = static_cast<float>(obj.width);
        const float height = static_cast<float>(obj.height);
        const float centerX = static_cast<float>(obj.centerX);
        const float centerY = static_cast<float>(obj.centerY);

        const float x_centered = (centerX / CAMERA_WIDTH_F) - 0.5f;
        const float y_centered = (centerY / CAMERA_HEIGHT_F) - 0.5f;
        const float width_norm = width / CAMERA_WIDTH_F;
        const float height_norm = height / CAMERA_HEIGHT_F;
        const float aspect_ratio = width / ((height > EPS) ? height : EPS);
        const float area_norm = (width * height) / (CAMERA_WIDTH_F * CAMERA_HEIGHT_F);

        result.push_back(x_centered);
        result.push_back(y_centered);
        result.push_back(width_norm);
        result.push_back(height_norm);
        result.push_back(aspect_ratio);
        result.push_back(area_norm);

        masks.push_back(1.0f);
    }

    while (static_cast<int>(masks.size()) < MAX_OBJECTS) {
        for (int j = 0; j < FEATURES_PER_OBJECT; ++j) {
            result.push_back(0.0f);
        }
        masks.push_back(0.0f);
    }

    for (float mask : masks) {
        result.push_back(mask);
    }

    return result;
}
