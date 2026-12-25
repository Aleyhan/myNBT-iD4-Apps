// SPDX-License-Identifier: GPL-3.0-only
// host tests for lock ownership, exact text matching and RAM record bytes
#include "apps/fault-codes/reader/files.hpp"
#include "apps/fault-codes/reader/units.hpp"
#include <assert.h>
#include <fstream>
#include <iterator>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace faults;

namespace {

std::string bytes(const char* path) {
    std::ifstream input(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

Operation reading() {
    Operation op;
    op.id = "005";
    op.action = "read";
    op.target = "all";
    return op;
}

void lockBusy() {
    bool busy = true;
    const int fd = lockReader("reader.lock", nowMs() + 100, busy);
    assert(fd >= 0 && !busy);
    const pid_t child = fork();
    assert(child >= 0);
    if (!child) {
        close(fd);
        const Millis started_ms = nowMs();
        const Operation op = reading();
        assert(lockReader("reader.lock", started_ms + 550, busy, &op, "progress") < 0 && busy);
        assert(nowMs() - started_ms >= 550);
        assert(bytes("progress") == "op 005 - waiting-lock 0 0\n");
        Operation clear = op;
        clear.action = "clear";
        const Millis clear_ms = nowMs();
        assert(lockReader("reader.lock", clear_ms + 2000, busy, &clear) < 0 && busy);
        assert(nowMs() - clear_ms < kLockRetryMs);
        _exit(0);
    }
    int result;
    assert(waitpid(child, &result, 0) == child && WIFEXITED(result) && !WEXITSTATUS(result));
    assert(!close(fd));
    const int next = lockReader("reader.lock", nowMs() + 100, busy);
    assert(next >= 0 && !busy && !close(next));
    assert(!access("reader.lock", F_OK));
}

void lockReleased() {
    bool busy = true;
    const int fd = lockReader("reader.lock", nowMs() + 100, busy);
    assert(fd >= 0);
    unlink("progress");
    const pid_t child = fork();
    assert(child >= 0);
    if (!child) {
        close(fd);
        const Operation op = reading();
        const int next = lockReader("reader.lock", nowMs() + 3000, busy, &op, "progress");
        assert(next >= 0 && !busy);
        _exit(0);
    }
    const Millis deadline_ms = nowMs() + 2000;
    while (access("progress", F_OK) && nowMs() < deadline_ms) usleep(1000);
    assert(bytes("progress") == "op 005 - waiting-lock 0 0\n");
    assert(!close(fd));
    int status;
    assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && !WEXITSTATUS(status));
}

Readings one(unsigned unit, const Reply& reply) { return Readings(1, Reading(unit, reply)); }

void exactTexts(const char* source) {
    const uint8_t list[] = {0x59, 2, 0xFF, 0x18, 0, 1, 0xAD, 0x00, 0, 2, 0x2C};
    const Reply reply = decode(Request(kRead), list, sizeof list, true);
    const Texts engine(source, one(kEngine, reply), nowMs() + 1000);
    assert(engine.fault(kEngine, 0x180001) == "Catalytic converter not cleaning well enough");
    assert(engine.fault(kHead, 0x180001).empty() && engine.name(kEngine) == "Engine");
    assert(engine.name(0x00) == "Junction box" && engine.name(0x03) == "Unit 03");

    const std::string dictionary = "A 63|" + std::string(60, 'n') + "\r\nC 63 180001|head\r\nC 12,13 180001|A\t" +
        std::string(130, 'x') + "\r\nC 12 180001|second\nC 12;13 000002|damaged\nC 1 000002|damaged\nA 12\n";
    assert(publish("dtc-texts.txt", dictionary));
    Readings both = one(kEngine, reply);
    both.push_back(Reading(kHead, reply));
    const Texts texts("dtc-texts.txt", both, nowMs() + 1000);
    assert(texts.fault(kEngine, 0x180001) == "A " + std::string(118, 'x'));
    assert(texts.fault(kHead, 0x180001) == "head" && texts.fault(kEngine, 2).empty());
    assert(texts.name(kHead) == std::string(40, 'n') && texts.name(kEngine) == "Unit 12");
    assert(!unlink("dtc-texts.txt"));
}

void unitFile() {
    assert(loadUnits("units").empty());
    Units units(1, 0x00);
    addUnits(units, everyAddress());
    assert(units.size() == everyAddress().size() && units[0] == 0 && units[1] == kEngine);
    assert(saveUnits("units", units) && loadUnits("units") == units);
    assert(publish("units", "units 1\n12\nF4\n") && loadUnits("units").empty());
    assert(publish("units", "12\n") && loadUnits("units").empty());
    assert(clearable(0x29) && clearable(kHead) && !clearable(0x01) && !clearable(0x30) && !clearable(kNoUnit));
}

void records() {
    Operation op = reading();
    assert(progress("progress", op, 0, "reading", 3, 31));
    assert(bytes("progress") == "op 005 00 reading 3 31\n");
    const uint8_t list[] = {0x59, 2, 0xFF, 0x18, 0, 1, 0xAD, 0};
    Reply reply = decode(Request(kRead), list, sizeof list, true);
    reply.total += 64;
    memcpy(reply.variant, "00ABCD", sizeof reply.variant);
    const Texts none;
    const std::string result = op.header() + unitRecord(Reading(kEngine, reply), none) +
                               unitRecord(Reading(kHead, Reply(kNoReply)), none) + "end done\n";
    assert(publish("result", result));
    assert(bytes("result") == "fault-codes 2\nop 005 read all\nunit 12 incomplete 1 1 FF 00ABCD Unit 12\n"
                              "fault 12 180001 AD \nmore 12 64\nunit 63 no-reply 0 0 00 - Unit 63\nend done\n");
    assert(clearRecord(kEngine, Reply(kOk)) == "clear 12 cleared\n");
    assert(clearRecord(kHead, negative(0x33, 3, kRefused)) == "clear 63 refused-33\n");
    assert(clearRecord(kEngine, negative(0x22, 5, kRoutineRefused)) == "clear 12 blocked-routine-22\n");
    assert(clearRecord(kEngine, Reply(kBusy)) == "clear 12 blocked-busy\n");
    assert(clearRecord(kHead, Reply()) == "clear 63 unknown\n");
    assert(clearRecord(kHead, Reply(kLate)) == "clear 63 blocked-late\n");

    assert(publish("log", std::string(kLogBytes, 'x')));
    logReply("log", op, kEngine, kRead, nowMs(), negative(0x31, 5, kRoutineRefused));
    const std::string log = bytes("log");
    assert(log.size() < kLogBytes && log.find(" 005 12 19 ") != std::string::npos);
    assert(log.find(" 5 routine-refused-31\n") != std::string::npos);
}

}

int main(int argc, char** argv) {
    assert(argc == 2);
    lockBusy();
    lockReleased();
    exactTexts(argv[1]);
    unitFile();
    records();
}
