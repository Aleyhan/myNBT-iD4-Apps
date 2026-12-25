// SPDX-License-Identifier: GPL-3.0-only
// fixed requests and decoded diagnostic replies
#ifndef FAULTS_PROTOCOL_HPP
#define FAULTS_PROTOCOL_HPP

#include "apps/fault-codes/units.hpp"
#include <stddef.h>
#include <stdint.h>
#include <vector>

namespace faults {

enum { kListed = 64, kReplyBytes = 4096, kReplyMs = 2000 };
enum State { kOk, kNoReply, kRefused, kIncomplete, kBusy, kPending, kRoutineRefused,
             kLink, kLate, kUnknown, kUnrelated };
// kUnits is the gateway's list of the control units this car was built with, read with service 22
enum Service { kIdentify = 0x22, kRead = 0x19, kClear = 0x14, kUnits = 0x3F07 };

struct Request {
    uint8_t unit;
    uint8_t bytes[4];
    size_t size;
    unsigned wait_ms;  // for the first reply
    explicit Request(Service service, unsigned unit = kEngine, unsigned wait_ms = kReplyMs);
    uint8_t service() const { return bytes[0]; }
};

struct Fault { unsigned code, status; };

struct Reply {
    State state;
    unsigned nrc, total, present;  // all faults of the unit and those that are present now, also past the list's end
    unsigned available;            // the status bits the unit supports
    size_t bytes;
    char variant[7];
    std::vector<Fault> faults;
    std::vector<uint8_t> units;
    explicit Reply(State state = kNoReply) : state(state), nrc(0), total(0), present(0), available(0),
                                          bytes(0), variant() {}
};

inline unsigned be16(const uint8_t* p) { return (unsigned(p[0]) << 8) | p[1]; }
Reply decode(const Request& req, const uint8_t* p, size_t size, bool complete);
Reply clearReply(Reply reply);
Reply negative(unsigned nrc, size_t size, State refusal);

}

#endif
