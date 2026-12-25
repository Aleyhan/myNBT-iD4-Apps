// SPDX-License-Identifier: GPL-3.0-only
// how long a read allows a clear, and what becomes of one, in the page fixture
#ifndef APPS_FAULT_CODES_PAGE_TEST_PAGE_CREDIT_HPP
#define APPS_FAULT_CODES_PAGE_TEST_PAGE_CREDIT_HPP

static std::string outcome() { return text(result_screen, heading_row); }

static void confirm(unsigned row) {
    bmw::focus(home);
    bmw::press(open_action, int(row));
    bmw::focus(unit_screen);
    bmw::focus(confirm_screen);
    bmw::press(clear_action);
    bmw::focus(result_screen);
}

static void read(const std::string& records, unsigned delay_ms = 0) {
    bmw::focus(home);
    bmw::press(read_action);
    char header[64];
    snprintf(header, sizeof header, "fault-codes 2\nop %u read all\n", fixture::operation);
    const std::string result = header + records + "end done\n";
    fixture::advanceTo(fixture::elapsed() + delay_ms);
    fixture::result_text = result.c_str();
    fixture::tick();
}

static const char units[] = "unit 12 ok 1 0 FF 0F1810 Engine\nfault 12 A1B201 08 A\n"
                            "unit 63 ok 1 0 FF 000DED Head unit\nfault 63 B70001 08 B\n";

static void readCredit() {
    stationary();
    confirm(0);
    assert(!fixture::clears && outcome() == "Read this unit again before clearing.");
    const uint64_t started = fixture::elapsed();
    read(units, 10000);
    fixture::advanceTo(started + 300000);
    stationary();
    for (unsigned i = 0; i < 2; ++i) {
        confirm(i);
        assert(!fixture::clears && outcome() == "Read this unit again before clearing.");
    }
}

static void answerClear(const char* outcome_line) {
    char result[200];
    snprintf(result, sizeof result, "fault-codes 2\nop %u clear 12\nclear 12 %s\nunit 12 no-reply 0 0 00 - Engine\n"
             "end done\n", fixture::operation, outcome_line);
    fixture::result_text = result;
    fixture::tick();
}

static void clearOutcomes() {
    fixture::lock_delay_ms = 5001;
    stationary();
    confirm(0);
    assert(!fixture::clears && outcome() == "Engine speed is unavailable or stale.");
    bmw::send(0, "{\"RPMSpeed\":800}");
    stationary();
    confirm(0);
    assert(!fixture::clears && outcome() == "Stop the engine before clearing.");
    fixture::advanceTo(fixture::elapsed() + 10000);
    stationary();
    confirm(0);
    assert(fixture::clears == 1);
    answerClear("blocked-late");
    assert(outcome() == "Clear not sent: took too long.");
    fixture::advanceTo(fixture::elapsed() + 60000);
    read(units);
    stationary();
    confirm(0);
    assert(fixture::clears == 2);
    answerClear("unknown");
    assert(outcome() == "Clear outcome unknown. Read again before clearing.");
}

#endif
