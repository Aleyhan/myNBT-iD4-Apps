// SPDX-License-Identifier: GPL-3.0-only
// one log line for each question: when, what, how long and the first bytes of the answer
#include "apps/xdrive/switch/report.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <stdio.h>

namespace xdrive {
using namespace unit_tunnel;
using page_runtime::now_ms;

namespace {
enum { shown_bytes = 32 };

const char* name(State state) {
    static const char* const names[] = {"silent", "answered", "refused", "tunnel-refused", "pending", "stray",
                                        "withheld", "broken"};
    return names[state];
}

void hex(const uint8_t* bytes, size_t size, char* text) {
    *text = 0;
    for (size_t i = 0; i < size && i < shown_bytes; ++i) text += sprintf(text, "%02X", bytes[i]);
}
}

void report(const Question& q, const Answer& a, uint64_t from) {
    char question[2 * sizeof q.uds + 1], answer[2 * shown_bytes + 1];
    hex(q.uds, q.size, question);
    hex(a.uds.empty() ? NULL : &a.uds[0], a.uds.size(), answer);
    const uint64_t now = now_ms();
    fprintf(stderr, "nbt_xdrive at=%u.%03u unit=%02X ask=%s %s bytes=%u nrc=%02X elapsed_ms=%u %s\n",
            unsigned(now / 1000), unsigned(now % 1000), q.unit, question, name(a.state), unsigned(a.uds.size()),
            a.code, unsigned(now - from), answer);
}
}
