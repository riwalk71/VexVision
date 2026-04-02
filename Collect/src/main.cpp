// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#include "vex.h"

#include "brain_ui.h"
#include "robot_config.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace vex;

vex::brain Brain;

constexpr int SAMPLE_PERIOD_MS = 200;
constexpr int MAX_OBJECTS_PER_SNAPSHOT = 24;

void emit_csv_rows_for_current_snapshot(
    vex::brain& brain,
    int sampleIndex,
    double xDegrees,
    double yDegrees
) {
    const int timestamp = static_cast<int>(brain.timer(vex::msec));
    const int objectCount = AIVision.objectCount;

    if (objectCount == 0) {
        std::printf(
            "%d,%d,%f,%f,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            timestamp,
            sampleIndex,
            xDegrees,
            yDegrees,
            -1,
            0,
            0,
            0,
            0,
            0,
            0,
            0,
            0
        );
        return;
    }

    for (int i = 0; i < objectCount; i++) {
        const auto& obj = AIVision.objects[i];

        std::printf(
            "%d,%d,%f,%f,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            timestamp,
            sampleIndex,
            xDegrees,
            yDegrees,
            i,
            objectCount,
            obj.exists ? 1 : 0,
            obj.centerX,
            obj.centerY,
            obj.width,
            obj.height,
            obj.originX,
            obj.originY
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
    bool calibrating = false;
    bool calibrated = false;
    bool collecting = false;

    double xZeroDeg = 0.0;
    double yZeroDeg = 0.0;
    double currentXDegrees = 0.0;
    double currentYDegrees = 0.0;

    //  Default the extents to one quarter wheel turn in each direction
    double xExtents = 90.0;
    double yExtents = 90.0;

    int nextSampleTime = 0;
    int samplesCollected = 0;
    int sampleIndex = 0;

    std::vector<DetectedBox> detectedBoxes;
    std::vector<PoseSample> collectedSamples;

    Brain.resetTimer();

    XTracker.resetPosition();
    YTracker.resetPosition();
    xZeroDeg = XTracker.position(degrees);
    yZeroDeg = YTracker.position(degrees);

    nextSampleTime = static_cast<int>(Brain.timer(msec));

    refresh_ui(calibrating, calibrated, collecting);
    draw_touch_boxes(
        Brain,
        calibrating,
        calibrated,
        collecting,
        detectedBoxes,
        collectedSamples,
        currentXDegrees,
        currentYDegrees,
        xExtents,
        yExtents
    );

    while (true) {
        AIVision.takeSnapshot(GOALORANGE, MAX_OBJECTS_PER_SNAPSHOT);
        detectedBoxes = read_detected_boxes_from_snapshot();

        currentXDegrees = XTracker.position(degrees) - xZeroDeg;
        currentYDegrees = YTracker.position(degrees) - yZeroDeg;

        if (calibrating) {
            const double absX = std::abs(currentXDegrees);
            if (absX > xExtents) {
                xExtents = absX;
            }

            if (currentYDegrees > yExtents) {
                yExtents = currentYDegrees;
            }
        }

        const int touched_box = get_touched_box(Brain);

        if (touched_box == BOX_CALIBRATE) {
            if (!calibrating && !calibrated) {
                calibrating = true;
                XTracker.resetPosition();
                YTracker.resetPosition();
                xZeroDeg = XTracker.position(degrees);
                yZeroDeg = YTracker.position(degrees);
            } else if (calibrating && !calibrated) {
                calibrating = false;
                calibrated = true;
            }

            refresh_ui(calibrating, calibrated, collecting);
        }

        if (touched_box == BOX_COLLECT && calibrated) {

            if (!collecting) {
                
                std::printf(
                    "t_ms,sample_index,x_degrees,y_degrees,obj_index,obj_count,exists,centerX,centerY,width,height,originX,originY\n"
                );

                collecting = true;
                samplesCollected = 0;
                collectedSamples.clear();

                XTracker.resetPosition();
                YTracker.resetPosition();
                xZeroDeg = XTracker.position(degrees);
                yZeroDeg = YTracker.position(degrees);
                
                nextSampleTime = static_cast<int>(Brain.timer(msec));
            } else {
                std::printf("__END__\n");
                collecting = false;
                collectedSamples.clear();
            }

            refresh_ui(calibrating, calibrated, collecting);
        }

        const int now = static_cast<int>(Brain.timer(msec));

        if(now >= nextSampleTime) {

            if (collecting) {
                
                if (
                    collectedSamples.empty() ||
                    (std::abs(collectedSamples.back().xDegrees - currentXDegrees) +
                    std::abs(collectedSamples.back().yDegrees - currentYDegrees)) > 2.0
                ) {
                    collectedSamples.push_back({currentXDegrees, currentYDegrees});

                    emit_csv_rows_for_current_snapshot(
                        Brain,
                        sampleIndex,
                        currentXDegrees,
                        currentYDegrees
                    );

                    samplesCollected++;
                    sampleIndex++;
                }
            }
            
            draw_touch_boxes(
                Brain,
                calibrating,
                calibrated,
                collecting,
                detectedBoxes,
                collectedSamples,
                currentXDegrees,
                currentYDegrees,
                xExtents,
                yExtents
            );

            nextSampleTime += SAMPLE_PERIOD_MS;
        }

        wait(5, msec);
    }
}