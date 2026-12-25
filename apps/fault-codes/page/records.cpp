// SPDX-License-Identifier: GPL-3.0-only
// validation of complete, matching fault reader records
#include "apps/fault-codes/page/record_fields.hpp"
#include <limits.h>

namespace faults {
const char* kindName(Kind kind) { return kind == read_memory ? "read" : kind == search_units ? "search" : "clear"; }

static bool unitLine(char* rest, UnitResult& unit, unsigned& expected) {
    const char* state = field(rest);
    if (same(state, "ok")) unit.state = ok;
    else if (same(state, "no-reply")) unit.state = no_reply;
    else if (same(state, "incomplete")) unit.state = incomplete;
    else if (same(state, "busy")) unit.state = busy;
    else if (refusal(state)) {
        unit.state = refused;
        strcpy(unit.refusal, state + 8);
    } else return false;
    uint64_t count;
    if (!decimal(field(rest), count) || count > fault_limit || (count && unit.state != ok && unit.state != incomplete))
        return false;
    uint64_t present;
    const char* available;
    if (!decimal(field(rest), present) || present > INT_MAX || !hex(available = field(rest), 2)) return false;
    unit.present = unsigned(present);
    unit.available = unsigned(16 * hexDigit(available[0]) + hexDigit(available[1]));
    const char* index = field(rest);
    if (!same(index, "-") && !hex(index, 6)) return false;
    if (!*rest || strlen(rest) > name_limit) return false;
    unit.identified = !same(index, "-");
    if (unit.identified) strcpy(unit.index, index);
    strcpy(unit.name, rest);
    expected = unsigned(count);
    return true;
}

static bool faultLine(char* rest, Fault& fault) {
    const char* code = field(rest);
    const char* status = field(rest);
    if (!hex(code, 6) || !hex(status, 2) || strlen(rest) > text_limit) return false;
    strcpy(fault.code, code);
    fault.status = (unsigned char)(16 * hexDigit(status[0]) + hexDigit(status[1]));
    strcpy(fault.text, rest);
    return true;
}

static bool clearLine(const char* rest, Result& result) {
    if (*result.outcome || !singleWord(rest, sizeof result.outcome)) return false;
    if (!same(rest, "cleared") && !same(rest, "no-reply") && !same(rest, "unknown") && !refusal(rest) &&
        !(strncmp(rest, "blocked-", 8) == 0 && rest[8])) return false;
    strcpy(result.outcome, rest);
    return true;
}

static bool endLine(const char* rest, Result& result) {
    if (same(rest, "done")) result.ending = done;
    else if (same(rest, "busy")) result.ending = locked;
    else if (strncmp(rest, "failed ", 7) == 0 && singleWord(rest + 7, sizeof result.reason)) {
        result.ending = failed;
        strcpy(result.reason, rest + 7);
    } else return false;
    return true;
}

static bool body(FILE* file, const Operation& op, Result& out) {
    static Fault spare;  // where a fault is checked that no longer fits
    UnitResult* current = 0;
    unsigned seen = 0, expected = 0;
    char buffer[192];
    while (line(file, buffer)) {
        char* rest = buffer;
        const char* key = field(rest);
        const bool complete = seen == expected;
        if (same(key, "end")) {
            if (!complete || !endLine(rest, out) || getc(file) != EOF || ferror(file)) return false;
            // a clear that was not sent brings no reading
            return out.ending != done || (op.kind == clear_memory ? *out.outcome != 0 : out.units != 0);
        }
        const unsigned unit = parseUnit(field(rest));
        if (unit == kNoUnit || (op.kind == clear_memory && unit != op.unit)) return false;
        if (same(key, "unit")) {
            if (!complete || out.units == kMostUnits || out.find(unit)) return false;
            if (op.kind == clear_memory && !*out.outcome) return false;
            current = &out.unit[out.units++];
            current->address = unit;
            current->first = out.faults;
            seen = 0;
            if (!unitLine(rest, *current, expected)) return false;
            continue;
        }
        if (same(key, "clear")) {
            if (op.kind != clear_memory || current || !clearLine(rest, out)) return false;
            continue;
        }
        if (!current || unit != current->address) return false;
        if (same(key, "fault")) {
            const bool room = out.faults < pool_limit;
            if (complete || !faultLine(rest, room ? out.fault[out.faults] : spare)) return false;
            ++seen;
            if (room) ++out.faults, ++current->count;
            else ++current->omitted;
        } else if (same(key, "more")) {
            uint64_t count;
            if (!complete || expected != fault_limit || !decimal(rest, count) || !count || count > INT_MAX)
                return false;
            expected = seen = 0;
            current->omitted += unsigned(count);
        } else return false;
    }
    return false;
}

bool parseResult(FILE* file, const Operation& op, Result& out) {
    memset(&out, 0, sizeof out);
    char buffer[192], target[4] = "all";
    if (op.unit != kNoUnit) snprintf(target, sizeof target, "%02X", op.unit);
    if (!line(file, buffer) || !same(buffer, "fault-codes 2") || !line(file, buffer)) return false;
    char* rest = buffer;
    if (!opField(rest, op.id) || !same(field(rest), kindName(op.kind)) || !same(rest, target)) return false;
    return body(file, op, out);
}

bool parseProgress(FILE* file, uint64_t id, Progress& out) {
    static const char* const steps[] = {"waiting-lock", "listing", "identifying", "reading", "clearing", "rereading"};
    char buffer[192];
    if (!line(file, buffer) || getc(file) != EOF || ferror(file)) return false;
    char* rest = buffer;
    if (!opField(rest, id)) return false;
    const char* unit = field(rest);
    const char* step = field(rest);
    uint64_t done, total;
    out.unit = parseUnit(unit);
    if ((out.unit == kNoUnit && !same(unit, "-")) || !decimal(field(rest), done) || !decimal(rest, total) ||
        done > total || total > kMostUnits) return false;
    out.done = unsigned(done);
    out.total = unsigned(total);
    for (unsigned i = 0; i < sizeof steps / sizeof *steps; ++i) {
        out.step = Step(i);
        if (same(step, steps[i])) return true;
    }
    return false;
}
}
