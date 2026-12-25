// SPDX-License-Identifier: GPL-3.0-only
// decode UDS replies and retain complete records from damaged fault lists
#include "apps/fault-codes/reader/protocol.hpp"
#include <stdio.h>

namespace faults {

Request::Request(Service service, unsigned unit, unsigned wait_ms)
    : unit(uint8_t(unit)), bytes(), size(service == kClear ? 4 : 3), wait_ms(wait_ms) {
    const bool list = service == kUnits;
    bytes[0] = list ? kIdentify : service;
    bytes[1] = list ? 0x3F : service == kIdentify ? 0xF1 : service == kRead ? 0x02 : 0xFF;
    bytes[2] = list ? 0x07 : service == kIdentify ? 0x50 : service == kRead ? 0x0C : 0xFF;
    bytes[3] = 0xFF;
}

// 62 3F 07, the number of units in two bytes and one address for each
static bool unitList(const uint8_t* p, size_t size, std::vector<uint8_t>& units) {
    if (size < 5 || p[1] != 0x3F || p[2] != 0x07 || be16(p + 3) != size - 5) return false;
    units.assign(p + 5, p + size);
    for (size_t i = 0; i < units.size(); ++i)
        if (units[i] > kLastUnit) return false;
    return !units.empty();
}

Reply clearReply(Reply reply) {
    if (reply.state != kOk && reply.state != kRefused && reply.state != kRoutineRefused) reply.state = kUnknown;
    return reply;
}

Reply negative(unsigned nrc, size_t size, State refusal) {
    Reply reply(nrc == 0x78 ? kPending : refusal);
    reply.nrc = nrc;
    reply.bytes = size;
    return reply;
}

Reply decode(const Request& req, const uint8_t* p, size_t size, bool complete) {
    Reply reply(kIncomplete);
    reply.bytes = size;
    if (!size) return reply;
    if (complete && size == 3 && p[0] == 0x7F && p[1] == req.service())
        return negative(p[2], size, kRefused);
    if (p[0] != req.service() + 0x40) return reply;
    if (req.service() == kClear) {
        if (complete && size == 1) reply.state = kOk;
    } else if (req.bytes[1] == 0x3F) {
        if (complete && unitList(p, size, reply.units)) reply.state = kOk;
    } else if (req.service() == kIdentify) {
        if (complete && size >= 6 && p[1] == 0xF1 && p[2] == 0x50) {
            snprintf(reply.variant, sizeof reply.variant, "%02X%02X%02X", p[3], p[4], p[5]);
            reply.state = kOk;
        }
    } else if (size >= 3 && p[1] == 0x02) {
        reply.available = p[2];
        for (size_t i = 3; i + 4 <= size; i += 4) {
            const Fault fault = {(unsigned(p[i]) << 16) | be16(p + i + 1), p[i + 3]};
            reply.present += fault.status & 1;
            if (reply.total++ < kListed) reply.faults.push_back(fault);
        }
        if (complete && (p[2] & req.bytes[2]) && (size - 3) % 4 == 0) reply.state = kOk;
    }
    return reply;
}

}
