// SPDX-License-Identifier: GPL-3.0-only
// where in the car a control unit's light is shown
#ifndef APPS_FAULT_CODES_PAGE_ZONES_HPP
#define APPS_FAULT_CODES_PAGE_ZONES_HPP

#include "apps/fault-codes/page/records.hpp"

namespace faults {
enum Zone { zone_engine, zone_gearbox, zone_front_axle, zone_rear_axle, zone_nose, zone_cabin, zone_roof, zone_tail,
            zones };
enum Light { dark, stored_light, present_light, lights };

inline Zone zone(unsigned unit) {
    switch (unit) {
    case 0x12: case 0x13: case 0x17: case 0x0A: return zone_engine;
    case 0x18: case 0x19: case 0x1A: return zone_gearbox;
    case 0x16: case 0x1C: case 0x29: case 0x30: case 0x39: case 0xA5: case 0xA6: return zone_front_axle;
    case 0x0B: case 0x0F: case 0x20: case 0x2A: case 0x2B: case 0x38: case 0x76: case 0xA7: case 0xA8:
        return zone_rear_axle;
    case 0x06: case 0x08: case 0x21: case 0x2C: case 0x43: case 0x44: case 0x57: case 0x64: return zone_nose;
    case 0x24: case 0x48: case 0x56: case 0x5D: case 0x5F: return zone_roof;
    case 0x07: case 0x0D: case 0x37: case 0x3A: case 0x4B: case 0x61: case 0x6B: case 0x71: case 0x77: return zone_tail;
    default: return zone_cabin;
    }
}

// a present fault outshines the stored ones of its place
inline void light(const Result& result, Light (&shown)[zones]) {
    for (unsigned i = 0; i < zones; ++i) shown[i] = dark;
    for (unsigned i = 0; i < result.units; ++i) {
        const UnitResult& unit = result.unit[i];
        if (!unit.count && !unit.omitted) continue;
        const Light one = unit.present ? present_light : stored_light;
        Light& spot = shown[zone(unit.address)];
        if (one > spot) spot = one;
    }
}
}
#endif
