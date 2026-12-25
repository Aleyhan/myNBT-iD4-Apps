// SPDX-License-Identifier: GPL-3.0-only
// format the fault memory page's result records
#include "apps/fault-codes/reader/files.hpp"
#include <stdio.h>

namespace faults {
namespace {

std::string withNrc(const char* prefix, unsigned nrc) {
    char text[32];
    snprintf(text, sizeof text, "%s-%02X", prefix, nrc);
    return text;
}

}

std::string Operation::header() const {
    return "fault-codes 2\nop " + id + " " + action + " " + target + "\n";
}

std::string outcome(const Reply& reply, bool clearing) {
    switch (reply.state) {
        case kOk: return clearing ? "cleared" : "ok";
        case kRefused: return withNrc("refused", reply.nrc);
        case kRoutineRefused: return clearing ? withNrc("blocked-routine", reply.nrc) : "incomplete";
        case kIncomplete: return clearing ? "unknown" : "incomplete";
        case kBusy: return clearing ? "blocked-busy" : "busy";
        case kLink: return clearing ? "blocked-link" : "no-reply";
        case kLate: return clearing ? "blocked-late" : "no-reply";
        default: return clearing ? "unknown" : "no-reply";
    }
}

std::string clearRecord(unsigned unit, const Reply& reply) {
    char prefix[16];
    snprintf(prefix, sizeof prefix, "clear %02X ", unit);
    return prefix + outcome(reply, true) + "\n";
}

std::string unitRecord(const Reading& reading, const Texts& texts) {
    const unsigned unit = reading.unit;
    const Reply& reply = reading.reply;
    char line[96];
    snprintf(line, sizeof line, "unit %02X %s %u %u %02X %s ", unit, outcome(reply, false).c_str(),
             unsigned(reply.faults.size()), reply.present, reply.available, reply.variant[0] ? reply.variant : "-");
    std::string record = line + texts.name(unit) + "\n";
    for (size_t i = 0; i < reply.faults.size(); ++i) {
        const Fault& fault = reply.faults[i];
        snprintf(line, sizeof line, "fault %02X %06X %02X ", unit, fault.code, fault.status);
        record += line + texts.fault(unit, fault.code) + "\n";
    }
    if (reply.total > reply.faults.size()) {
        snprintf(line, sizeof line, "more %02X %u\n", unit, reply.total - unsigned(reply.faults.size()));
        record += line;
    }
    return record;
}

}
