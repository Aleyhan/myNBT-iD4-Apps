// SPDX-License-Identifier: GPL-3.0-only
// the head unit's MOST server in place of the DSI library, so the real client registers and sends to a pretend car
#ifndef PLATFORM_ENGINE_CONTROL_TEST_SERVER_HOST_HPP
#define PLATFORM_ENGINE_CONTROL_TEST_SERVER_HOST_HPP
#include "platform/unit-tunnel/unit-tunnel.hpp"
#include <string>

// what a test's control unit answers: empty for silence, a single byte for a refusal by the head unit's routine
static std::vector<uint8_t> answerOf(uint8_t unit, const std::vector<uint8_t>& uds);

namespace nbt {
using namespace most;
DsiClient::DsiClient()
    : attached_(false), attachedCb_(NULL), dataCb_(NULL), user_(NULL), gate_(NULL), withheld_(false) {}
void DsiClient::putString(std::vector<uint8_t>&, const char*) {}
bool DsiClient::setNotification(uint32_t) { return passes(); }
void DsiClient::setCallbacks(AttachedCb a, DataCb d, void* user) {
    attachedCb_ = a;
    dataCb_ = d;
    user_ = user;
}
bool DsiClient::open(const char*, const char*, int, int) {
    attachedCb_(this, user_);
    return true;
}
bool DsiClient::sendRequest(uint32_t id, const std::vector<uint8_t>& p) {
    const uint8_t client[] = {7, 0, 0, 0, 0x63, 0x20}, tunnel[] = {1, 0, 0, 0, 4, 0x10, 0xF0, 6};
    if (!passes()) return false;
    if (id == kReqRegisterClient) dataCb_(this, 0, kInfoClientResponse, 0, client, sizeof client, user_);
    if (id == kReqRegisterDevCtrls) dataCb_(this, 0, kAttrRegistry, 0, tunnel, sizeof tunnel, user_);
    Msg m;
    if (id != kReqProcessMessage || !parseMessage(&p[4], p.size() - 4, m)) return true;
    const uint8_t unit = m.data[6];
    const std::vector<uint8_t> uds = answerOf(unit, std::vector<uint8_t>(m.data.begin() + 9, m.data.end()));
    if (uds.empty()) return true;
    const uint8_t routine[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, unit, 0, uint8_t(uds.size())};
    const uint8_t outer[] = {0xF0, 0x63, 0x7F, 0x31, uds[0]};
    if (uds.size() == 1) m.data.assign(outer, outer + sizeof outer);
    else {
        m.data.assign(routine, routine + sizeof routine);
        m.data.insert(m.data.end(), uds.begin(), uds.end());
    }
    m.varTag = 2;
    m.src = 0x1004;
    m.dst = 0x2063;
    m.opType = kOpStatus;
    const std::vector<uint8_t> message = buildMessage(m);
    dataCb_(this, 0, kInfoMessage, 0, &message[0], message.size(), user_);
    return true;
}
}
#endif
