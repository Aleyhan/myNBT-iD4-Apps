// SPDX-License-Identifier: GPL-3.0-only
// pace one operation over the control units of the car
#ifndef FAULTS_SCAN_HPP
#define FAULTS_SCAN_HPP

#include "apps/fault-codes/reader/files.hpp"
#include "apps/fault-codes/reader/units.hpp"

namespace faults {

struct Paths {
    const char* result;
    const char* progress;
    const char* log;
    const char* lock;
};

std::string scan(const Paths& paths, const Operation& operation, const std::string& folder,
                 Millis started_ms, Millis deadline_ms);

}

#endif
