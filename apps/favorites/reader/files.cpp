// SPDX-License-Identifier: GPL-3.0-only
// RAM files and diagnostic channel table for the Favorites reader
#include "apps/favorites/home.h"
#include "apps/favorites/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_FAV_LOCK, RAM3_FAV_WANT, RAM3_FAV_DID, RAM3_FAV_DID ".new",
                                   FAV_CHANNELS};

// MEVD1725 boost/rail/lambda/air/oil, GSB231 gearbox, and four DSC RDCi slots configured at install
const sport::Channel sport::channels[] = {
    {0x12, 0x4205, 2}, {0x12, 0x4AB0, 2}, {0x12, 0x58EF, 2}, {0x12, 0x5837, 2},
    {0x12, 0x5889, 2}, {0x12, 0x5816, 2}, {0x12, 0x580F, 1}, {0x12, 0x4201, 2},
    {0x18, 0xDA12, 2}, {0x12, 0x4425, 2},
    {0x00, 0x0000, 0}, {0x00, 0x0000, 0}, {0x00, 0x0000, 0}, {0x00, 0x0000, 0}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
