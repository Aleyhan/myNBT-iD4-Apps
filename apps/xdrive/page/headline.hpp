// SPDX-License-Identifier: GPL-3.0-only
// the line below the buttons: the drive, or why there is none
#ifndef APPS_XDRIVE_PAGE_HEADLINE_HPP
#define APPS_XDRIVE_PAGE_HEADLINE_HPP
#include "apps/xdrive/page/readings.hpp"

namespace xdrive {
// running: iDrive reports an engine speed above zero; have: the drive is read or still held
inline const char* headline(const Readings& car, bool running, Drive shown, bool have, bool settled) {
    if (car.ruledOut()) return "Not supported in this car.";
    if (!have) return !settled ? "Checking..." : car.asleep() ? "Start the engine." : "No xDrive data.";
    switch (shown) {
        case all_wheels: return "All-wheel drive.";
        case rear_wheels: return "Rear-wheel drive.";
        case standby: return running ? "State not confirmed." : "Start the engine.";
        case fallback: return car.engine_off ? "Start the engine." : "Transfer case fallback.";
        default: return "State not confirmed.";
    }
}
}
#endif
