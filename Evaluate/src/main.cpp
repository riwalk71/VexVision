// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#include "vex.h"

#include "brain_ui.h"
#include "camera_detections.h"
#include "dense_network.h"
#include "horizontal_model_weights.h"
#include "proximity_model_weights.h"
#include "vision_config.h"

#include <vector>

using namespace vex;

vex::brain Brain;

constexpr int EVAL_PERIOD_MS = 100;
constexpr int MAX_OBJECTS_PER_SNAPSHOT = 24;

//  This must match the sort order used when training
constexpr SortingMethod MODEL_SORTING_METHOD = SortingMethod::LEFT_TO_RIGHT;

int main() {
    DenseNetwork horizontalNetwork(HORIZONTAL_NETWORK_DEF);
    DenseNetwork proximityNetwork(PROXIMITY_NETWORK_DEF);

    std::vector<float> horizontalOutput;
    std::vector<float> proximityOutput;

    Brain.resetTimer();

    int nextEvalTime = 0;

    while (true) {
        int now = static_cast<int>(Brain.timer(msec));

        if (now >= nextEvalTime) {

            std::vector<DetectedObject> detections = capture_camera_detections(
                AIVision,
                GOALORANGE, 
                MAX_OBJECTS_PER_SNAPSHOT,
                MODEL_SORTING_METHOD
            );

            std::vector<float> input = detections_to_input_vector(detections);

            horizontalNetwork.evaluate(input, horizontalOutput);
            proximityNetwork.evaluate(input, proximityOutput);

            draw_evaluation_screen(
                Brain,
                detections,
                horizontalOutput,
                proximityOutput
            );

            nextEvalTime += EVAL_PERIOD_MS;
        }

        wait(5, msec);
    }
}