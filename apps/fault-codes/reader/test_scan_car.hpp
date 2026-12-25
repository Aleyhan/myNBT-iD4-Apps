// SPDX-License-Identifier: GPL-3.0-only
// a car made of a few control units behind the MOST client, on a clock that skips the waiting
#ifndef APPS_FAULT_CODES_READER_TEST_SCAN_CAR_HPP
#define APPS_FAULT_CODES_READER_TEST_SCAN_CAR_HPP

#include "apps/fault-codes/reader/hsfz.hpp"
#include "apps/fault-codes/reader/most_transport.hpp"
#include <assert.h>
#include <atomic>
#include <string>
#include <string.h>
#include <unistd.h>

using namespace faults;

namespace {
std::atomic<Millis> skipped_ms(0);
std::string asked;  // unit and service of every question
bool gateway_lists, link_up = true, list_damaged;
unsigned link_lasts = 1000;  // questions
const uint8_t engine_faults[] = {0x59, 2, 0xFF, 0x18, 0, 1, 0x2F, 0x14, 0, 1, 0x28}, no_faults[] = {0x59, 2, 0xFF};
const uint8_t brakes_denied[] = {0x7F, 0x19, 0x22}, index_reply[] = {0x62, 0xF1, 0x50, 0x0F, 0x1B, 0xD0};
const uint8_t unit_list[] = {0x62, 0x3F, 7, 0, 5, 0x00, 0x10, 0x12, 0x29, 0x63}, cleared[] = {0x54};
}

extern "C" int __real_clock_gettime(clockid_t clock, timespec* time);
extern "C" int __wrap_clock_gettime(clockid_t clock, timespec* time) {
    assert(!__real_clock_gettime(clock, time));
    time->tv_sec += skipped_ms / 1000;
    time->tv_nsec += (skipped_ms % 1000) * 1000000;
    time->tv_sec += time->tv_nsec / 1000000000;
    time->tv_nsec %= 1000000000;
    return 0;
}
extern "C" int __wrap_nanosleep(const timespec* wait, timespec*) {
    skipped_ms.fetch_add(wait->tv_sec * 1000 + wait->tv_nsec / 1000000);
    return usleep(150);
}

namespace nbt {
DsiClient::DsiClient() {}

namespace most {
Client::Client() {}
bool Client::setTap(TapCb cb, void* user) { tap_ = cb; tapUser_ = user; return true; }
bool Client::setInfoTap(InfoTapCb cb, void* user) { infoTap_ = cb; infoTapUser_ = user; return true; }
bool Client::addLinkListener(LinkCb cb, void* user) { listeners_[0].cb = cb; listeners_[0].user = user; return true; }
bool Client::addDevCtrl(uint16_t) { return true; }
unsigned Client::deviceId() const { return 0x2063; }
LinkState Client::state() const { return asked.size() / 5 < link_lasts ? kUp : kDetached; }

bool Client::start(const char*) {
    const uint8_t registry[] = {1, 0, 0, 0, 4, 0x10, 0xF0, 6};
    if (!link_up) return false;
    infoTap_(kAttrRegistry, registry, sizeof registry, infoTapUser_);
    listeners_[0].cb(kUp, listeners_[0].user);
    return true;
}

bool Client::send(const Msg& msg) {
    const uint8_t unit = msg.data[6], service = msg.data[9];
    char note[8];
    snprintf(note, sizeof note, "%02X%02X ", unit, service);
    asked += note;
    const auto reply = [&](const uint8_t* uds, size_t size) {
        std::vector<uint8_t> data = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, unit, 0, uint8_t(size)};
        data.insert(data.end(), uds, uds + size);
        const View view = {0, 1, 0, uint16_t(deviceId()), 0x1004, 6, 0xF0, 0x050, 0xC, 1, &data[0], data.size(), 0};
        tap_(view, kNormal, tapUser_);
    };
    if (service == kIdentify && msg.data[10] == 0x3F) {
        std::vector<uint8_t> list(unit_list, unit_list + sizeof unit_list);
        if (list_damaged) list.back() = 0xF4;
        if (gateway_lists) reply(&list[0], list.size());
    } else if (unit == 0x12 || unit == 0x29 || unit == 0x10) {
        if (service == kIdentify) reply(index_reply, sizeof index_reply);
        else if (service == kClear) reply(cleared, sizeof cleared);
        else if (unit == 0x12) reply(engine_faults, sizeof engine_faults);
        else if (unit == 0x29) reply(brakes_denied, sizeof brakes_denied);
        else reply(no_faults, sizeof no_faults);
    } else if (unit == 0x00) {
        // the head unit's own routine gives up on the junction box, and its answer names no unit
        const uint8_t outer[] = {0xF0, 0x63, 0x7F, 0x31, 0x25};
        const View view = {0, 1, 0, uint16_t(deviceId()), 0x1004, 6, 0xF0, 0x050, 0xC, 1, outer, sizeof outer, 0};
        tap_(view, kNormal, tapUser_);
    }
    return true;
}
}
}

void faults::Hsfz::disconnect() {}
Reply faults::Hsfz::ask(const Request& req, Millis, Millis) {
    Reply reply(kOk);
    reply.available = 0xFF;
    if (req.service() == kIdentify) strcpy(reply.variant, "000DED");
    return reply;
}

#endif
