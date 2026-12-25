// SPDX-License-Identifier: GPL-3.0-only
// whole reads, searches and clears against the pretend car
#include "apps/fault-codes/reader/scan.hpp"
#include "apps/fault-codes/reader/test_scan_car.hpp"
#include <sys/wait.h>

namespace {
// DSI lives until its process ends, so every operation gets a process of its own, as in the car
void expect(const char* action, const std::string& records, const std::string& questions, unsigned unit = kNoUnit) {
    const pid_t child = fork();
    assert(child >= 0);
    if (!child) {
        const Paths paths = {"scan-result", "scan-progress", "scan-log", "scan-lock"};
        Operation op;
        op.id = "7";
        op.action = action;
        op.target = unit == kNoUnit ? "all" : "29";
        op.unit = unit;
        const Millis from = nowMs();
        const std::string got = scan(paths, op, ".", from, from + (op.clear() ? kClearMs : kReadMs));
        const std::string want = "fault-codes 2\nop 7 " + op.action + " " + op.target + "\n" + records;
        const bool right = got == want && (questions.empty() || asked == questions);
        if (!right) fprintf(stderr, "%s\n%s\n", got.c_str(), asked.c_str());
        _exit(!right);
    }
    int status;
    assert(waitpid(child, &status, 0) == child && !status);
}
}

int main() {
    alarm(60);
    unlink("units");
    const std::string head = "unit 63 ok 0 0 FF 000DED Unit 63\n",
        brakes = "unit 29 refused-22 0 0 00 0F1BD0 Unit 29\n",
        engine = "unit 12 ok 2 1 FF 0F1BD0 Unit 12\nfault 12 180001 2F \nfault 12 140001 28 \n",
        gateway = "unit 10 ok 0 0 FF 0F1BD0 Unit 10\n", silent = "unit 00 no-reply 0 0 00 - Unit 00\n";
    link_up = false;
    expect("read", head + "end failed link\n", "");
    link_up = gateway_lists = true;
    // a unit the gateway names and that stays silent is told, but not asked the next time
    expect("read", head + engine + silent + gateway + brakes + "end done\n",
           "1022 1219 1222 0019 1019 1022 2919 2922 ");
    expect("read", head + engine + gateway + brakes + "end done\n", "1219 1222 1019 1022 2919 2922 ");
    unlink("units");
    // a list with an address that cannot be one is no list
    list_damaged = true;
    expect("read", head + engine + gateway + brakes + "end done\n", "");
    unlink("units");
    list_damaged = gateway_lists = false;
    expect("read", head + engine + gateway + brakes + "end done\n", "");
    gateway_lists = true;
    expect("search", head + engine + silent + gateway + brakes + "end done\n", "");
    // a link that breaks leaves the known units as they are
    link_lasts = 6;
    expect("search", head + engine + silent + gateway + "end failed link\n", "1022 1219 1222 0019 1019 1022 ");
    assert(loadUnits("units").size() == 4);
    link_lasts = 1000;
    expect("clear", "clear 29 cleared\n" + brakes + "end done\n", "2914 2919 2922 ", 0x29);
    // the link breaks between the clear and the read, so nobody knows the unit's faults any more
    link_lasts = 1;
    expect("clear", "clear 29 cleared\nunit 29 no-reply 0 0 00 - Unit 29\nend done\n", "2914 ", 0x29);
    link_lasts = 1000;
    // a clear that was not sent brings no reading, so the page keeps the one it has
    bool busy;
    assert(lockReader("scan-lock", nowMs() + 100, busy) >= 0);
    expect("clear", "clear 29 blocked-busy\nend done\n", "", 0x29);
    expect("clear", "end failed unit\n", "", 0x30);
}
