// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the battery reader shares with its page; the lock is the one every reader takes
#include "apps/battery/home.h"
#include "apps/battery/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_BATTERY_LOCK, RAM3_BATTERY_WANT, RAM3_BATTERY_DID, RAM3_BATTERY_DID ".new",
                                   BATTERY_CHANNELS};

// the DDE7's; the page asks for nothing without the channels file that an install writes
const sport::Channel sport::channels[] = {
    {0x12, 0x428D, 2}, {0x12, 0x4286, 2}, {0x12, 0x428C, 2}, {0x12, 0x4290, 1}, {0x12, 0x4283, 2},
    {0x12, 0x4289, 1}, {0x12, 0x428A, 1}, {0x12, 0x428B, 1}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
