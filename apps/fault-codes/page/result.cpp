// SPDX-License-Identifier: GPL-3.0-only
// one unit of a result and its faults in the shared pool
#include "apps/fault-codes/page/records.hpp"
#include <string.h>

namespace faults {
const UnitResult* Result::find(unsigned address) const {
    for (unsigned i = 0; i < units; ++i)
        if (unit[i].address == address) return &unit[i];
    return 0;
}

void Result::replace(const Result& other, unsigned address) {
    UnitResult* here = const_cast<UnitResult*>(find(address));
    const UnitResult* next = other.find(address);
    if (!here || !next) return;
    const unsigned first = here->first, count = here->count;
    memmove(&fault[first], &fault[first + count], (faults - first - count) * sizeof *fault);
    faults -= count;
    for (unsigned i = 0; i < units; ++i)
        if (unit[i].first > first) unit[i].first -= count;
    *here = *next;
    here->first = faults;
    if (here->count > pool_limit - faults) {
        here->omitted += here->count - (pool_limit - faults);
        here->count = pool_limit - faults;
    }
    memcpy(&fault[faults], &other.fault[next->first], here->count * sizeof *fault);
    faults += here->count;
}
}
