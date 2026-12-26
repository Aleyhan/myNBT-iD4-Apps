// SPDX-License-Identifier: GPL-3.0-only
// what a car without an automatic gearbox can say about neutral, clutch and brake; it only reads
#ifndef APPS_XDRIVE_SWITCH_CHECK_HPP
#define APPS_XDRIVE_SWITCH_CHECK_HPP
#include "platform/unit-tunnel/unit-tunnel.hpp"
#include <string>

namespace xdrive {
// checked, gearbox-answers, cancelled, no-link; the answers go into the log
std::string check(unit_tunnel::Tunnel& tunnel);
}
#endif
