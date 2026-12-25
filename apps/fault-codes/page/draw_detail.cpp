// SPDX-License-Identifier: GPL-3.0-only
// one fault with its status, or one unit without faults
#include "apps/fault-codes/page/page.hpp"
#include "platform/idrive/data_table.hpp"

namespace faults {
static void aboutFault(const UnitResult& unit, const Fault& fault, char* text, size_t capacity) {
    static const char* const labels[] = {
        "Test failed now", "Pending", "Confirmed", "Failed since last clear", "Warning lamp requested"
    };
    static const unsigned masks[] = {1, 4, 8, 32, 128};
    int used = snprintf(text, capacity, "%s  %s\n%s", fault.code, unit.name,
                        fault.text[0] ? fault.text : "Description unavailable");
    // what the unit does not support stays unsaid
    for (unsigned i = 0; i < 5 && used > 0 && size_t(used) < capacity; ++i) {
        if (!(unit.available & masks[i])) continue;
        used += snprintf(text + used, capacity - used, "\n%s: %s", labels[i], fault.status & masks[i] ? "Yes" : "No");
    }
}

static void aboutUnit(const UnitResult& unit, char* text, size_t capacity) {
    snprintf(text, capacity, "%s\nNo faults\nAddress: %02X\nSoftware index: %s", unit.name, unit.address,
             unit.identified ? unit.index : "unknown");
}

bool Page::drawDetail(unsigned) {
    if (listed_) return true;
    char text[512] = "Fault unavailable";
    if (place_ >= 0 && fault_ >= 0 && unsigned(fault_) < shown_.unit[place_].count)
        aboutFault(shown_.unit[place_], shown_.fault[shown_.unit[place_].first + fault_], text, sizeof text);
    if (place_ == Overview::clean_row) {
        int row = fault_;
        for (unsigned i = 0; row >= 0 && i < shown_.units; ++i)
            if (Overview::isClean(shown_, i) && !row--) aboutUnit(shown_.unit[i], text, sizeof text);
    }
    // one Richtext cell: iDrive wraps the description and keeps the line breaks
    bmw::DataTable<1> lines;
    lines.put(0, 0, text);
    return drawList(detail, lines);
}
}
