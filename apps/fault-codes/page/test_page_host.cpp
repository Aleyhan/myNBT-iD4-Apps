// SPDX-License-Identifier: GPL-3.0-only
// simulated focus, buttons, CDS and RAM records through the page
#include "apps/fault-codes/page/test_page_framework.hpp"
#include "apps/fault-codes/ram_files.h"

using namespace faults;

static std::string text(unsigned state, unsigned slot) { return bmw::models[model(state, slot)]; }
static bool visible(unsigned state, unsigned slot) { return bmw::visibility[component(state, slot)]; }
static const std::vector<std::string>& list(unsigned state) { return bmw::lists[model(state, list_row)]; }
static unsigned lamp(Zone zone) { return bmw::images[first_light + zone] - light_images; }

static void stationary() {
    bmw::send(0, "{\"RPMSpeed\":0}");
    bmw::send(1, "{\"speedActual\":0}");
}

// the reader's answer to the operation under way
static void answer(const std::string& records, const char* target = "all") {
    static std::string text;
    char header[64];
    static const char* const names[] = {"read", "search", "clear"};
    snprintf(header, sizeof header, "fault-codes 2\nop %u %s %s\n", fixture::operation, names[fixture::kind], target);
    text = header + records;
    fixture::result_text = text.c_str();
    // a tick can belong to a post from before
    while (fixture::result_text) fixture::tick();
}

static void open(unsigned row) {
    bmw::focus(home);
    bmw::press(open_action, int(row));
    bmw::focus(unit_screen);
}

static void readPage() {
    bmw::focus(home);
    assert(list(home).empty() && !visible(home, heading_row) && lamp(zone_engine) == dark);
    bmw::press(read_action);
    bmw::press(read_action);
    assert(fixture::reads == 1);
    fixture::progress_text = "op 1 12 reading 2 31\n";
    fixture::tick();
    assert(text(home, heading_row) == "Reading 3 of 31 ..." && !visible(home, search_row));
    answer("unit 63 no-reply 0 0 00 - Head unit\n"
           "unit 12 ok 2 1 7F 0F1810 Engine\nfault 12 A1B201 AD \nfault 12 A1B202 28 Text\n"
           "unit 40 ok 0 0 FF 0F0990 Keys\nunit 18 ok 1 0 FF 0F14B0 Gearbox\nfault 18 4E9100 28 Oil\n"
           "unit 30 ok 1 0 FF 0F0710 Steering\nfault 30 480001 28 Angle\nend done\n");
    assert(text(home, heading_row) == "4 faults in 3 of 5 units" && visible(home, search_row));
    assert(list(home).size() == 5 && list(home)[0] == "Engine: 2 faults\n1 present");
    assert(list(home)[1] == "Gearbox: 1 fault");
    assert(list(home)[3] == "1 unit without faults" && list(home)[4] == "Head unit: no reply");
    assert(lamp(zone_engine) == present_light && lamp(zone_gearbox) == stored_light && lamp(zone_cabin) == dark);
}

static void unitAndDetail() {
    open(0);
    assert(text(unit_screen, heading_row) == "Engine: 2 faults, 1 present" && visible(unit_screen, clear_row));
    assert(list(unit_screen).size() == 2 && list(unit_screen)[0] == "A1B201 Description unavailable. Present");
    assert(list(unit_screen)[1] == "A1B202 Text. Stored" && !visible(unit_screen, notice_row));
    bmw::press(detail_action, 0);
    bmw::focus(detail);
    assert(list(detail).size() == 1 && list(detail)[0] == "A1B201  Engine\nDescription unavailable\n"
           "Test failed now: Yes\nPending: Yes\nConfirmed: Yes\nFailed since last clear: Yes");
    bmw::focus(unit_screen);
    bmw::press(detail_action, 7);
    assert(list(detail)[0] == "Fault unavailable");
    // steering faults are for a workshop, and units without faults share a row
    open(2);
    assert(!visible(unit_screen, clear_row) && text(unit_screen, notice_row) == "Have these cleared by a workshop.");
    open(3);
    assert(text(unit_screen, heading_row) == "1 unit without faults" && list(unit_screen).size() == 1);
    bmw::press(detail_action, 0);
    bmw::focus(detail);
    assert(list(detail)[0] == "Keys\nNo faults\nAddress: 40\nSoftware index: 0F0990");
    open(9);
    assert(text(unit_screen, heading_row) == "Not read" && list(unit_screen).empty());
}

static void confirmClear() {
    bmw::focus(confirm_screen);
    bmw::press(clear_action);
    bmw::focus(confirm_screen, false);
    bmw::focus(result_screen);
}

static void clearPage() {
    fixture::advanceTo(33000);
    stationary();
    open(1);
    bmw::focus(result_screen);
    assert(!fixture::clears && text(result_screen, heading_row) == "No clear request to show.");
    bmw::focus(confirm_screen);
    assert(text(confirm_screen, heading_row) == "Gearbox");
    bmw::focus(result_screen);
    assert(!fixture::clears && text(result_screen, heading_row) == "Open confirmation and select Clear now.");
    confirmClear();
    assert(fixture::clears == 1 && fixture::unit == 0x18);
    fixture::progress_text = "op 2 18 rereading 0 0\n";
    fixture::tick();
    assert(text(result_screen, heading_row) == "Reading again ...");
    answer("clear 18 cleared\nunit 18 ok 0 0 FF 0F14B0 Gearbox\nend done\n", "18");
    assert(text(result_screen, heading_row) == "Fault memory cleared.");
    assert(text(result_screen, notice_row) == "Gearbox: no faults");
    bmw::focus(result_screen, false);
    bmw::focus(result_screen);
    assert(fixture::clears == 1 && text(result_screen, heading_row) == "Fault memory cleared.");
    bmw::focus(home);
    assert(text(home, heading_row) == "3 faults in 2 of 5 units" && lamp(zone_gearbox) == dark);
    assert(list(home)[2] == "2 units without faults");
}

#include "apps/fault-codes/page/test_page_detail.hpp"

// the page log names each launch, verdict, unit and blocked clear
static void journalLines() {
    FILE* file = fopen(RAM3_FAULTS_PAGE_LOG, "r");
    assert(file);
    std::string text;
    char chunk[512];
    for (size_t got; (got = fread(chunk, 1, sizeof chunk, file)) > 0;) text.append(chunk, got);
    fclose(file);
    const char* wanted[] = {"scan launch action=read ecu=all op=", "scan result op=", "action=clear ecu=18",
                            "ecu=63 index=na state=no_reply", "ecu=12 index=0F1810", "scan stopped op=",
                            "clear blocked ecu=18 sent=no reason=\""};
    for (unsigned i = 0; i < sizeof wanted / sizeof *wanted; ++i) assert(text.find(wanted[i]) != std::string::npos);
}

int main() {
    assert(!system("mkdir -p \"$(dirname " RAM3_FAULTS_PAGE_LOG ")\""));
    static bmw::IDispatcher dispatcher;
    static bmw::Bundle bundle;
    static Page page(dispatcher, "FaultCodes", bundle, bundle);
    page.schedule();
    fixture::advanceTo(4000);
    fixture::waitForPost();
    assert(fixture::dispatch());
    for (unsigned i = 0; i < 2; ++i) assert(bmw::cds[i].object);
    readPage();
    unitAndDetail();
    clearPage();
    failures();
    revokedClear();
    anotherClear();
    leaving();
    blurDuringList();
    silentCds();
    journalLines();
    page.close();
    assert(bmw::stopped == 1);
}
