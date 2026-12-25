// SPDX-License-Identifier: GPL-3.0-only
// diagnostic addresses the reader and the page agree on
#ifndef APPS_FAULT_CODES_UNITS_HPP
#define APPS_FAULT_CODES_UNITS_HPP

namespace faults {

enum { kGateway = 0x10, kEngine = 0x12, kHead = 0x63, kLastUnit = 0xEF, kNoUnit = 0x100, kMostUnits = 96 };

// Restraints, steering, the parking brake, the immobiliser and high voltage are read only: their faults belong in
// front of somebody who then tests the system.
inline bool clearable(unsigned unit) {
    static const unsigned char kept[] = {0x01, 0x4D, 0x4E, 0x02, 0x0E, 0x16, 0x2B, 0x30, 0x65, 0x2A, 0x40,
                                         0x07, 0x0A, 0x14, 0x15, 0x1A, 0x1B, 0x3A};
    for (unsigned i = 0; i < sizeof kept; ++i)
        if (kept[i] == unit) return false;
    return unit <= kLastUnit;
}

}

#endif
