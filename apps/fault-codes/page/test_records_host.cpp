// SPDX-License-Identifier: GPL-3.0-only
// result and progress records, the shared pool of faults and the order of the units
#include "apps/fault-codes/page/overview.hpp"
#include "apps/fault-codes/page/zones.hpp"
#include <assert.h>
#include <string>
#include <string.h>

using namespace faults;

static const Operation read = {42, read_memory, kNoUnit, 0}, clear = {43, clear_memory, 0x29, 0};
static const std::string header = "fault-codes 2\nop 42 read all\n", clear_header = "fault-codes 2\nop 43 clear 29\n";
static Result parsed;

static bool result(const std::string& text, const Operation& operation = read) {
    FILE* file = tmpfile();
    assert(file && fwrite(text.data(), 1, text.size(), file) == text.size());
    rewind(file);
    const bool valid = parseResult(file, operation, parsed);
    fclose(file);
    return valid;
}

static bool progress(const char* line, uint64_t id, Progress& out) {
    FILE* file = tmpfile();
    assert(file && fputs(line, file) >= 0);
    rewind(file);
    const bool valid = parseProgress(file, id, out);
    fclose(file);
    return valid;
}

static std::string many(const char* unit, unsigned count) {
    std::string text;
    const std::string line = std::string("fault ") + unit + " A1B201 08 " + std::string(120, 'x') + "\n";
    while (count--) text += line;
    return text;
}

static void unitStates() {
    assert(result(header + "unit 63 no-reply 0 0 00 - Head unit\nunit 00 ok 0 0 FF 0F0110 Junction box\n"
                  "unit 12 ok 2 1 FF 0F1810 Engine\nfault 12 A1B201 AD Low fuel pressure\nfault 12 E10001 08 \n"
                  "unit 29 refused-31 0 0 00 - Brakes (DSC)\nunit 18 incomplete 1 0 FF - Gearbox\n"
                  "fault 18 E10001 04 \nend done\n"));
    assert(parsed.units == 5 && parsed.faults == 3 && parsed.unit[1].address == 0 && parsed.unit[1].state == ok);
    const UnitResult& engine = *parsed.find(0x12);
    assert(engine.count == 2 && engine.identified);
    assert(!strcmp(engine.index, "0F1810") && !strcmp(engine.name, "Engine"));
    assert(!strcmp(parsed.fault[engine.first].text, "Low fuel pressure"));
    assert(!strcmp(parsed.find(0x29)->refusal, "31") && !parsed.find(0x29)->identified && !parsed.find(0x40));
    const Overview order(parsed);
    assert(order.rows == 5 && order.faulty == 2 && order.faults == 3 && order.clean == 1);
    assert(order.unit(0) == 2 && order.unit(1) == 4 && order.unit(2) == Overview::clean_row && order.unit(3) == 0);
    assert(order.partial && engine.present == 1 && engine.available == 0xFF);
    assert(order.unit(5) == Overview::no_row && order.unit(-1) == Overview::no_row);
    Light shown[zones];
    light(parsed, shown);
    assert(shown[zone_engine] == present_light && shown[zone_gearbox] == stored_light);
    assert(shown[zone_cabin] == dark);
    assert(result(header + "end busy\n") && parsed.ending == locked);
    assert(result(header + "unit 63 ok 0 0 FF - Head unit\nend failed link\n"));
    assert(parsed.ending == failed && parsed.units == 1);
}

static void malformed() {
    const std::string unit = "unit 12 ok 1 1 FF - Engine\n", fault = "fault 12 A1B201 AD x\n";
    assert(result(header + unit + fault + "end done\n"));
    const std::string bad[] = {
        unit + fault, unit + fault + "end done", unit + fault + "end done\nextra\n", "end done\n", unit + "end done\n",
        unit + fault + fault + "end done\n", unit + "fault 18 A1B201 AD x\nend done\n",
        unit + fault + unit + fault + "end done\n",
        "unit F4 ok 0 0 FF - Tester\nend done\n", "unit 12 ok 0 0 FF -\nend done\n",
        "unit 12 ok 0 0 FF ABC Engine\nend done\n", "unit 12 ok 0 0 - Engine\nend done\n",
        "unit 12 refused-31 1 0 00 - Engine\n" + fault + "end done\n", unit + "fault 12 !1B201 AD x\nend done\n",
        unit + "fault 12 A1B201 AD " + std::string(121, 'x') + "\nend done\n", unit + fault + "more 12 5\nend done\n"
    };
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) assert(!result(header + bad[i]));
    const Operation other = {43, read_memory, kNoUnit, 0}, search = {42, search_units, kNoUnit, 0};
    assert(!result(header + unit + fault + "end done\n", other));
    assert(!result(header + unit + fault + "end done\n", search));
    assert(!result("fault-codes 1\nop 42 read all\n" + unit + fault + "end done\n"));
}

static void pool() {
    std::string text = header;
    const char* const units[] = {"10", "12", "18", "19", "29", "30", "40", "60", "63"};
    for (unsigned i = 0; i < 9; ++i)
        text += std::string("unit ") + units[i] + " ok 64 0 FF - Name\n" + many(units[i], 64);
    assert(result(text + "more 63 5\nend done\n") && parsed.faults == pool_limit);
    assert(parsed.find(0x60)->count == 64 && !parsed.find(0x60)->omitted);
    assert(!parsed.find(0x63)->count && parsed.find(0x63)->omitted == 69 && Overview(parsed).faults == 9 * 64 + 5);
    assert(!result(header + "unit 12 ok 64 0 FF - Engine\n" + many("12", 64) + "more 12 5\nmore 12 2\nend done\n"));
}

static void clears() {
    static Result all;
    assert(result(header + "unit 12 ok 1 0 FF - Engine\nfault 12 000001 08 a\n"
                  "unit 29 ok 2 0 FF - Brakes\nfault 29 000002 08 b\n"
                  "fault 29 000003 08 c\nunit 18 ok 1 0 FF - Gearbox\nfault 18 000004 08 d\nend done\n"));
    all = parsed;
    assert(result(clear_header + "clear 29 cleared\nunit 29 ok 1 1 FF - Brakes\nfault 29 000005 09 e\nend done\n",
                  clear));
    assert(!strcmp(parsed.outcome, "cleared"));
    all.replace(parsed, 0x29);
    assert(all.units == 3 && all.faults == 3 && all.find(0x29)->count == 1);
    assert(!strcmp(all.fault[all.find(0x12)->first].text, "a") && !strcmp(all.fault[all.find(0x29)->first].text, "e"));
    assert(!strcmp(all.fault[all.find(0x18)->first].text, "d"));
    assert(result(clear_header + "clear 29 blocked-busy\nend done\n", clear));
    all.replace(parsed, 0x29);
    assert(all.find(0x29)->count == 1);
    assert(!result(clear_header + "unit 29 ok 0 0 FF - Brakes\nend done\n", clear));
    assert(!result(clear_header + "clear 12 cleared\nend done\n", clear));
}

static void progressSteps() {
    Progress p;
    assert(progress("op 42 - waiting-lock 0 0\n", 42, p) && p.step == waiting_lock && p.unit == kNoUnit);
    assert(progress("op 42 00 reading 3 31\n", 42, p) && p.step == reading && !p.unit && p.done == 3 && p.total == 31);
    assert(progress("op 42 63 rereading 0 0\n", 42, p) && p.step == rereading);
    const char* const bad[] = {"op 43 63 reading 0 0\n", "op 42 63 launching 0 0\n", "op 42 63 reading 0 0\nextra\n",
                               "op 42 63 reading\n", "op 42 63 reading 5 4\n", "op 42 63 reading 0 500\n"};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) assert(!progress(bad[i], 42, p));
}

int main() {
    unitStates();
    malformed();
    pool();
    clears();
    progressSteps();
}
