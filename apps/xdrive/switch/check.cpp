// SPDX-License-Identifier: GPL-3.0-only
// the readings that could one day stand in for P; none of them decides anything yet
#include "apps/xdrive/switch/check.hpp"
#include "apps/xdrive/switch/operation.hpp"
#include "apps/xdrive/switch/report.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <unistd.h>

namespace xdrive {
using page_runtime::now_ms;

namespace {
enum { software = 0xF150, gateway = 0x10, body = 0x40, rpm_pid = 0x0C, speed_pid = 0x0D };

// 3F07 the car's units; 402E neutral, clutch and a turning engine; 5FF2 a petrol engine's gearbox, then single values
// for the same; DBE4 the wheels
const Question reads[] = {
    Question::data(gateway, 0x3F07), Question::data(engine, software), Question::data(engine, 0x402E),
    Question::data(engine, 0x5FF2), Question::data(engine, 0x4ACC), Question::data(engine, 0x4782),
    Question::data(engine, 0x4FDE), Question::data(engine, 0x4801), Question::data(engine, 0x4800),
    Question::data(engine, 0x5881), Question::data(stability, 0xDBE1), Question::data(stability, 0xDBE4),
    Question::data(transfer_case, 0x4002), Question::data(transfer_case, 0x4004), Question::live(rpm_pid),
    Question::live(speed_pid)
};

// the head unit takes three seconds to give up a unit that is not there, and refuses other questions until then
Answer ask(Tunnel& tunnel, const Question& question) {
    const uint64_t from = now_ms();
    const Answer answer = tunnel.ask(question, from + Tunnel::pending_ms);
    report(question, answer, from);
    usleep(gap_ms * 1000);
    return answer;
}
}

std::string check(Tunnel& tunnel) {
    for (unsigned i = 0; i < sizeof reads / sizeof reads[0]; ++i) {
        if (cancelled) return "cancelled";
        if (ask(tunnel, reads[i]).state == broken) return "no-link";
    }
    // units that can be missing come last; the parking brake's switch D130 is in the body unit of some cars
    if (softwareIndex(ask(tunnel, Question::data(gearbox, software)))) return "gearbox-answers";
    if (softwareIndex(ask(tunnel, Question::data(body, software)))) ask(tunnel, Question::data(body, 0xD130));
    return "checked";
}
}
