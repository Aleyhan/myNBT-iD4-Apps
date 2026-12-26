// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the cylinder reader shares with its page; the lock is the one every reader takes
#include "apps/cylinder-balance/home.h"
#include "apps/cylinder-balance/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_CYLINDERS_LOCK, RAM3_CYLINDERS_WANT, RAM3_CYLINDERS_DID,
                                   RAM3_CYLINDERS_DID ".new", CYLINDERS_CHANNELS};

// the N55's and a diesel's count; the page asks for nothing without the channels file that an install writes
const sport::Channel sport::channels[] = {
    {0x12, 0x4A30, 2}, {0x12, 0x4A31, 2}, {0x12, 0x4A32, 2}, {0x12, 0x4A33, 2}, {0x12, 0x4A34, 2},
    {0x12, 0x4A35, 2}, {0, 0, 0}, {0, 0, 0}, {0x12, 0x5956, 1}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
