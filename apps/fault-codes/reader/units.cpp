// SPDX-License-Identifier: GPL-3.0-only
// the file with the units that answered, one address per line, and the addresses for a full search
#include "apps/fault-codes/reader/units.hpp"
#include <algorithm>
#include <fstream>
#include <stdio.h>
#include <stdlib.h>

namespace faults {
namespace {

const char kHeader[] = "units 1";

// addresses the diagnostic group table names for F-series cars, the most common ones first
const unsigned char kAddresses[] = {
    0x12, 0x10, 0x18, 0x29, 0x40, 0x60, 0x01, 0x30, 0x72, 0x78, 0x00, 0x56, 0x1C, 0x19, 0x2A, 0x64, 0x20, 0x67, 0x73,
    0x5D, 0x5E, 0x61, 0x37, 0x6D, 0x6E, 0x6B, 0x13, 0x17, 0x02, 0x3D, 0x21, 0x06, 0x08, 0x71, 0x36, 0x39, 0x76, 0x38,
    0x16, 0x2B, 0x2C, 0x57, 0x5F, 0x50, 0x0B, 0x0D, 0x0E, 0x0F, 0x04, 0x07, 0x1A, 0x3A, 0x24, 0x26, 0x2E, 0x31, 0x48,
    0x49, 0x4A, 0x4B, 0x4D, 0x4E, 0x68, 0x69, 0x6A, 0x74, 0x75, 0x77, 0x79, 0x7B, 0xA5, 0xA6, 0xA7, 0xA8, 0x43, 0x44
};

}

void addUnits(Units& units, const Units& more) {
    for (size_t i = 0; i < more.size() && units.size() < kMostUnits; ++i)
        if (more[i] <= kLastUnit && std::find(units.begin(), units.end(), more[i]) == units.end())
            units.push_back(more[i]);
}

Units everyAddress() { return Units(kAddresses, kAddresses + sizeof kAddresses); }

// empty when the file is missing or damaged: then the car is asked again
Units loadUnits(const std::string& path) {
    std::ifstream file(path.c_str());
    std::string line;
    Units units;
    if (!std::getline(file, line) || line != kHeader) return units;
    while (std::getline(file, line)) {
        char* end;
        const unsigned long unit = strtoul(line.c_str(), &end, 16);
        if (line.size() != 2 || *end || unit > kLastUnit) return Units();
        addUnits(units, Units(1, unsigned(unit)));
    }
    return units;
}

bool saveUnits(const std::string& path, const Units& units) {
    // a fixed name, so the Apps Manager can remove what a cut write leaves behind
    const std::string temporary = path + ".tmp";
    FILE* file = fopen(temporary.c_str(), "w");
    if (!file) return false;
    bool written = fprintf(file, "%s\n", kHeader) > 0;
    for (size_t i = 0; i < units.size(); ++i) written = fprintf(file, "%02X\n", units[i]) > 0 && written;
    written = fclose(file) == 0 && written;
    if (written && rename(temporary.c_str(), path.c_str()) == 0) return true;
    remove(temporary.c_str());
    return false;
}

}
