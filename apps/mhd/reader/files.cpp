// SPDX-License-Identifier: GPL-3.0-only
// the engine unit's index, the one thing the MHD page reads by itself
#include "apps/mhd/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_MHD_LOCK, RAM3_MHD_WANT, RAM3_MHD_DID, RAM3_MHD_DID ".new", NULL};

const sport::Channel sport::channels[] = {{0x12, 0xF150, 0}};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
