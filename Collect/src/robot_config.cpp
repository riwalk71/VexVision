// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#include "robot_config.h"

vex::aivision::colordesc REDBLOCK(1, 129, 31, 59, 20, 0.50);
vex::aivision::colordesc BLUEBLOCK(2, 36, 72, 110, 20, 0.50);
vex::aivision::colordesc GOALORANGE(1, 213, 140, 77, 10, 0.2);

vex::aivision AIVision(vex::PORT1, REDBLOCK, BLUEBLOCK, GOALORANGE);

vex::rotation XTracker(vex::PORT2, false);
vex::rotation YTracker(vex::PORT3, false);