// SPDX-License-Identifier: GPL-3.0-only
// what the page log says about each read and clear, one key=value line per decision
#ifndef APPS_FAULT_CODES_PAGE_JOURNAL_HPP
#define APPS_FAULT_CODES_PAGE_JOURNAL_HPP

#include "apps/fault-codes/page/records.hpp"
#include "apps/fault-codes/page/runtime_paths.hpp"
#include <stdarg.h>

namespace faults {
namespace journal {
struct UnitCode {
    char text[4];
    explicit UnitCode(unsigned unit) {
        if (unit > kLastUnit) snprintf(text, sizeof text, "all");
        else snprintf(text, sizeof text, "%02X", unit);
    }
};

inline const char* state(Status status) {
    static const char* const names[] = {"missing", "ok", "no_reply", "refused", "incomplete", "busy"};
    return names[status];
}

inline const char* ending(Ending end) { return end == done ? "done" : end == locked ? "locked" : "failed"; }

inline void say(const char* format, ...) __attribute__((format(printf, 1, 2)));
inline void say(const char* format, ...) {
    char line[200];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof line, format, args);
    va_end(args);
    log(line);
}

inline void launch(const Operation& op, Kind kind, unsigned unit, bool started) {
    const UnitCode ecu(unit);
    if (started) say("scan launch action=%s ecu=%s op=%llu result=started", kindName(kind), ecu.text,
                     (unsigned long long)op.id);
    else say("scan launch action=%s ecu=%s op=na result=failed", kindName(kind), ecu.text);
}

// the reason is the sentence the driver sees, so the log names the same check
inline void blocked(unsigned unit, const char* reason) {
    say("clear blocked ecu=%s sent=no reason=\"%s\"", UnitCode(unit).text, reason);
}

inline void unresolved(const Operation& op, const char* why, uint64_t elapsed_ms) {
    say("scan unresolved op=%llu action=%s ecu=%s reason=%s elapsed_ms=%llu clear=%s",
        (unsigned long long)op.id, kindName(op.kind), UnitCode(op.unit).text, why, (unsigned long long)elapsed_ms,
        op.kind == clear_memory ? "unknown" : "na");
}

// one line for the verdict, then one per unit the operation covered
inline void result(const Operation& op, const Result& r, uint64_t elapsed_ms) {
    say("scan result op=%llu action=%s ecu=%s end=%s reason=%s clear=%s elapsed_ms=%llu", (unsigned long long)op.id,
        kindName(op.kind), UnitCode(op.unit).text, ending(r.ending), *r.reason ? r.reason : "na",
        *r.outcome ? r.outcome : "na", (unsigned long long)elapsed_ms);
    for (unsigned i = 0; i < r.units; ++i) {
        const UnitResult& u = r.unit[i];
        say("scan unit op=%llu ecu=%s index=%s state=%s listed=%u omitted=%u nrc=%s", (unsigned long long)op.id,
            UnitCode(u.address).text, u.identified ? u.index : "na", state(u.state), u.count, u.omitted,
            *u.refusal ? u.refusal : "na");
    }
}
}
}
#endif
