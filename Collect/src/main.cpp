#include "vex.h"

#include "brain_ui.h"
#include "robot_config.h"

#include <cstdio>
#include <vector>

using namespace vex;

vex::brain Brain;

constexpr int SAMPLE_PERIOD_MS = 200;
constexpr int TARGET_SAMPLE_COUNT = 100;
constexpr int MAX_OBJECTS_PER_SNAPSHOT = 24;


// Emit one CSV row per detected object for a single snapshot/frame.
void emit_csv_rows_for_current_snapshot(
    vex::brain& brain,
    int selectedNeuron,
    int selectedProximity,
    int sampleIndex,
    double xDegrees,
    double yDegrees
) {
    const int timestamp = static_cast<int>(brain.timer(vex::msec));
    const int objectCount = AIVision.objectCount;
    const int runId = selectedProximity * 7 + selectedNeuron;

    // Emit one explicit row for "no objects found"
    if (objectCount == 0) {
        std::printf(
            "%d,%d,%d,%d,%d,%f,%f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            timestamp,          // t_ms
            sampleIndex,        // sample_index
            runId,              // run_id
            selectedNeuron,     // selected neuron
            selectedProximity,  // selected proximity
            0.0,                  // x_degrees
            0.0,                  // y_degrees
            -1,                 // obj_index
            0,                  // obj_count
            0,                  // exists
            0,                  // centerX
            0,                  // centerY
            0,                  // width
            0,                  // height
            0,                  // originX
            0,                  // originY
            0,                  // id
            0                   // score
        );
        return;
    }

    for (int i = 0; i < objectCount; i++) {
        const auto& obj = AIVision.objects[i];

        std::printf(
            "%d,%d,%d,%d,%d,%f,%f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%ld,%d\n",
            timestamp,                  // t_ms
            sampleIndex,                // sample_index
            runId,                      // run_id
            selectedNeuron,             // selected neuron
            selectedProximity,          // selected proximity
            xDegrees,                   // x_degrees
            yDegrees,                   // y_degrees
            i,                          // obj_index
            objectCount,                // obj_count
            obj.exists ? 1 : 0,         // exists
            obj.centerX,
            obj.centerY,
            obj.width,
            obj.height,
            obj.originX,
            obj.originY,
            obj.id,
            obj.score
        );
    }
}

std::vector<DetectedBox> read_detected_boxes_from_snapshot() {
    std::vector<DetectedBox> boxes;

    const int objectCount = AIVision.objectCount;
    for (int i = 0; i < objectCount; ++i) {
        const auto& obj = AIVision.objects[i];

        if (!obj.exists) {
            continue;
        }

        boxes.push_back({
            obj.originX,
            obj.originY,
            obj.width,
            obj.height
        });
    }

    return boxes;
}

int main() {
    int selectedNeuron = 3;
    int selectedProximity = PROX_MID;
    bool collecting = false;
    
    double xZeroDeg = 0.0;
    double yZeroDeg = 0.0;

    int nextSampleTime = 0;
    int samplesCollected = 0;
    
    std::vector<DetectedBox> detectedBoxes;

    Brain.resetTimer();
    refresh_boxes(selectedNeuron, selectedProximity, collecting);
    draw_touch_boxes(Brain, collecting, detectedBoxes);

    // CSV header
    std::printf(
        "t_ms,sample_index,run_id,selected_neuron,selected_proximity,x_degrees,y_degrees,obj_index,obj_count,exists,centerX,centerY,width,height,originX,originY,id,score\n"
    );

    while (true) {
        const int touched_box = get_touched_box(Brain, collecting);

        if (touched_box != BOX_NONE) {
            
            if (touched_box == BOX_COLLECT) {
                
                if (!collecting) {
                    
                    collecting = true;
                    samplesCollected = 0;
                    detectedBoxes.clear();

                    XTracker.resetPosition();
                    YTracker.resetPosition();
                    xZeroDeg = XTracker.position(degrees);
                    yZeroDeg = YTracker.position(degrees);

                    nextSampleTime = static_cast<int>(Brain.timer(msec));
                }

            } else if (!collecting) {
                if (touched_box >= 0 && touched_box <= 6) {
                    selectedNeuron = touched_box;
                } else if (touched_box == BOX_PROX_NEAR) {
                    selectedProximity = PROX_NEAR;
                } else if (touched_box == BOX_PROX_MID) {
                    selectedProximity = PROX_MID;
                } else if (touched_box == BOX_PROX_FAR) {
                    selectedProximity = PROX_FAR;
                }
            }

            refresh_boxes(selectedNeuron, selectedProximity, collecting);
            draw_touch_boxes(Brain, collecting, detectedBoxes);
        }

        if (collecting) {
            AIVision.takeSnapshot(GOALORANGE, MAX_OBJECTS_PER_SNAPSHOT);
            detectedBoxes = read_detected_boxes_from_snapshot();

            const int now = static_cast<int>(Brain.timer(msec));
            if (now >= nextSampleTime) {

                emit_csv_rows_for_current_snapshot(
                    Brain,
                    selectedNeuron,
                    selectedProximity,
                    samplesCollected,
                    XTracker.position(degrees) - xZeroDeg,
                    YTracker.position(degrees) - yZeroDeg
                );

                samplesCollected++;
                nextSampleTime += SAMPLE_PERIOD_MS;

                if (samplesCollected >= TARGET_SAMPLE_COUNT) {
                    collecting = false;
                    detectedBoxes.clear();
                    refresh_boxes(selectedNeuron, selectedProximity, collecting);
                }

                draw_touch_boxes(Brain, collecting, detectedBoxes);
            }
        }

        wait(5, msec);
    }
}