// SPDX-License-Identifier: GPL-3.0-only
// the log of nbt_xdrive, which the Manager saves
#ifndef APPS_XDRIVE_SWITCH_REPORT_HPP
#define APPS_XDRIVE_SWITCH_REPORT_HPP
#include "platform/unit-tunnel/unit-tunnel.hpp"

namespace xdrive {
void report(const unit_tunnel::Question& question, const unit_tunnel::Answer& answer, uint64_t from_ms);
}
#endif
