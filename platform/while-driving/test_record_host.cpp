// SPDX-License-Identifier: GPL-3.0-only
// which apps get a yes, and one search for all pages of one start of the head unit
#include "platform/while-driving/record.hpp"
#include <assert.h>
#include <string>

using namespace while_driving;

namespace {
Apps shared;
unsigned searches;
const char* step;
std::string said, setting, record;

void log(const char* message) { said = message; }
const char* search(Apps*& apps) {
    ++searches;
    assert(access(record.c_str(), F_OK) == 0);  // an end of iDrive in here must leave its mark
    apps = &shared;
    return step;
}

HostText text(const char* name, uint32_t capacity, uint16_t* outside) {
    HostText result = HostText();
    result.length = strlen(name);
    result.capacity = capacity;
    uint16_t* const to = capacity > 7 ? outside : result.characters.inside;
    for (unsigned i = 0; i < result.length; ++i) to[i] = name[i];
    if (capacity > 7) result.characters.outside = outside;
    return result;
}

void reads_short_and_long_names() {
    uint16_t room[40];
    Apps apps = Apps();
    assert(apps.add("GForce") && apps.add("Battery") && apps.add("OilPressure") && apps.add("GForce"));
    assert(apps.allows(text("GForce", 7, room)) && apps.allows(text("Battery", 7, room)));
    assert(apps.allows(text("GForce", 15, room)) && apps.allows(text("OilPressure", 15, room)));
    assert(apps.allows(text("NbtAndroidAuto", 15, room)));
    assert(!apps.allows(text("Radio", 7, room)) && !apps.allows(text("GForces", 7, room)));
    assert(!apps.allows(text("Gforce", 7, room)) && !apps.allows(text("", 7, room)));
    HostText strange = text("GForce", 7, room);
    strange.length = 0x460047;
    assert(!apps.allows(strange));
}

void refuses_what_does_not_fit() {
    Apps apps = Apps();
    assert(!apps.add("a name that is too long for the list"));
    char name[] = "App00";
    for (unsigned i = 0; i < 32; ++i) {
        name[3] = '0' + i / 10;
        name[4] = '0' + i % 10;
        assert(apps.add(name));
    }
    assert(!apps.add("OneMore") && apps.add("App07"));
}

void page(int process, const char* name) {
    const Files files = {setting.c_str(), record.c_str()};
    said = "";
    allow(files, process, search, name, log);
}

void searches_once() {
    uint16_t room[40];
    page(7, "GForce");
    assert(!searches && said.empty() && access(record.c_str(), F_OK) != 0);  // off
    close(open(setting.c_str(), O_WRONLY | O_CREAT, 0644));
    page(7, "GForce");
    assert(searches == 1 && said == "while driving: usable, iDrive asks this page");
    page(7, "Battery");
    assert(searches == 1 && said == "while driving: usable");
    assert(shared.allows(text("GForce", 7, room)) && shared.allows(text("Battery", 7, room)));
    page(8, "XDrive");  // iDrive was restarted
    assert(searches == 1 && said.find("locked") != std::string::npos);
    assert(!shared.allows(text("XDrive", 7, room)));
}

void takes_only_a_whole_record() {
    const int file = open(record.c_str(), O_WRONLY | O_TRUNC);
    assert(write(file, "1 7 9f3", 7) == 7 && !close(file));
    assert(!read_record(record.c_str(), 7));
    assert(write_record(record.c_str(), O_TRUNC, 7, &shared) && read_record(record.c_str(), 7) == &shared);
    assert(!read_record(record.c_str(), 8));
}

void does_not_repeat_a_failed_search() {
    unlink(record.c_str());
    step = "object";
    page(9, "GForce");
    assert(searches == 2 && said == "while driving: iDrive left alone, stopped at object");
    page(9, "Battery");
    assert(searches == 2 && said.find("locked") != std::string::npos);
}
}

int main() {
    char scratch[64];
    snprintf(scratch, sizeof scratch, "/tmp/while-driving-%d", int(getpid()));
    setting = scratch + std::string("-setting");
    record = scratch + std::string("-record");
    reads_short_and_long_names();
    refuses_what_does_not_fit();
    searches_once();
    takes_only_a_whole_record();
    does_not_repeat_a_failed_search();
    unlink(setting.c_str());
    unlink(record.c_str());
}
