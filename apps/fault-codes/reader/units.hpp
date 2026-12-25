// SPDX-License-Identifier: GPL-3.0-only
// which control units to ask: the ones found before, the gateway's list or every address an F-series car can have
#ifndef FAULTS_READER_UNITS_HPP
#define FAULTS_READER_UNITS_HPP

#include "apps/fault-codes/units.hpp"
#include <string>
#include <vector>

namespace faults {

typedef std::vector<unsigned> Units;

Units loadUnits(const std::string& path);
bool saveUnits(const std::string& path, const Units& units);
// adds what is not in the list yet
void addUnits(Units& units, const Units& more);
Units everyAddress();

}

#endif
