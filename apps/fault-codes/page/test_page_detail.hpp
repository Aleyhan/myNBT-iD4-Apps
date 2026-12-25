// SPDX-License-Identifier: GPL-3.0-only
// failed operations, a clear stopped by the engine, leaving the page and focus changes in the page fixture
#ifndef APPS_FAULT_CODES_PAGE_TEST_PAGE_DETAIL_HPP
#define APPS_FAULT_CODES_PAGE_TEST_PAGE_DETAIL_HPP

static void failures() {
    bmw::focus(home);
    bmw::press(search_action);
    fixture::progress_text = 0;
    fixture::tick();
    assert(fixture::kind == search_units && list(home).empty());
    fixture::result_text = "fault-codes 2\nop 1 search all\nunit 12 ok 0 0 FF - Engine\nend done\n";
    fixture::tick();
    assert(list(home).empty() && text(home, heading_row) == "No complete result from the diagnostic reader.");
    bmw::press(read_action);
    fixture::next_event = timed_out;
    fixture::tick();
    assert(text(home, heading_row) == "The reader did not finish in time.");
    bmw::press(read_action);
    answer("unit 63 ok 0 0 FF 000DED Head unit\nend failed link\n");
    assert(text(home, heading_row) == "The head unit has no link to the other units." && list(home).size() == 1);
    bmw::press(read_action);
    answer("end busy\n");
    assert(text(home, heading_row) == "Another app uses the diagnostic link. Try again.");
}

static void revokedClear() {
    fixture::advanceTo(fixture::elapsed() + 60000);
    bmw::focus(home);
    bmw::press(read_action);
    answer("unit 63 ok 2 0 FF 000DED Head unit\nfault 63 B70001 08 A\nfault 63 B70002 08 B\nend done\n");
    stationary();
    open(0);
    confirmClear();
    assert(fixture::clears == 2 && fixture::unit == kHead && !fixture::revokes);
    // the engine starting while the clear waits stops the reader before it sends
    bmw::send(0, "{\"RPMSpeed\":800}");
    assert(fixture::revokes == 1);
    // after the clear's last moment the reader is left to report what the unit answered
    fixture::advanceTo(fixture::elapsed() + 2100);
    bmw::send(0, "{\"RPMSpeed\":800}");
    assert(fixture::revokes == 1);
    answer("clear 63 unknown\nunit 63 no-reply 0 0 00 - Head unit\nend done\n", "63");
    assert(text(result_screen, heading_row) == "Clear outcome unknown. Read again before clearing.");
    assert(text(result_screen, notice_row) == "Head unit: no reply");
}

// a clear still being read back does not lend its result to the next one
static void anotherClear() {
    fixture::advanceTo(fixture::elapsed() + 60000);
    bmw::focus(home);
    bmw::press(read_action);
    answer("unit 12 incomplete 1 0 0C 0F1810 Engine\nfault 12 A1B201 08 A\nunit 18 ok 1 0 FF 0F14B0 Gearbox\n"
           "fault 18 4E9100 28 B\nunit 63 ok 1 0 FF 000DED Head unit\nfault 63 B70001 08 C\nend done\n");
    assert(text(home, heading_row) == "3+ faults in 3 of 3 units" && list(home)[0] == "Engine: 1 fault or more");
    stationary();
    open(1);
    confirmClear();
    assert(fixture::clears == 3 && fixture::unit == 0x18);
    fixture::advanceTo(fixture::elapsed() + 11000);
    stationary();
    open(2);
    confirmClear();
    assert(fixture::clears == 3 && text(result_screen, heading_row) == "A diagnostic reader is still running.");
    answer("clear 18 cleared\nunit 18 ok 0 0 FF 0F14B0 Gearbox\nend done\n", "18");
    assert(text(result_screen, heading_row) == "A diagnostic reader is still running.");
    assert(text(result_screen, notice_row) == "Head unit: 1 fault");
}

static void leaving() {
    bmw::focus(home);
    bmw::press(read_action);
    fixture::progress_text = 0;
    // iDrive's own popups take the focus for a moment
    bmw::focus(home, false);
    fixture::advanceTo(fixture::elapsed() + 3000);
    fixture::tick();
    assert(!fixture::abandoned);
    fixture::advanceTo(fixture::elapsed() + 3000);
    while (!fixture::abandoned) fixture::tick();
    assert(fixture::abandoned == 1);
    bmw::focus(home);
    assert(text(home, heading_row) == "Reading stopped." && list(home).empty());
}

static void focusUnit() {
    bmw::focus(home, false);
    bmw::focus(unit_screen);
}

// a split change can blur a screen while its list goes to iDrive: the lock is free then, and the new screen is drawn
static void blurDuringList() {
    bmw::press(read_action);
    answer("unit 12 ok 1 0 FF - Engine\nfault 12 A1B201 08 A\nend done\n");
    bmw::press(open_action, 0);
    bmw::focus(home, false);
    bmw::lists.clear();
    bmw::models.clear();
    bmw::inside_model = focusUnit;
    bmw::focus(home);
    assert(!bmw::inside_model);
    assert(list(unit_screen).size() == 1 && text(unit_screen, heading_row) == "Engine: 1 fault");
    bmw::focus(unit_screen, false);
}

static void silentCds() {
    bmw::focus(home);
    const unsigned before = bmw::cds_gets;
    for (unsigned i = 0; i < 12; ++i) fixture::tick();
    const unsigned asked = bmw::cds_gets - before;
    assert(asked >= 2 && asked <= 6);
}

#endif
