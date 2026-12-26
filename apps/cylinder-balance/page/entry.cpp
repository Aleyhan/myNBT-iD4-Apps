// SPDX-License-Identifier: GPL-3.0-only
// the Cylinder balance plugin: the Sport page with the cylinders' screen and its files
#include "apps/cylinder-balance/page/balance_page.hpp"
#include "apps/cylinder-balance/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(CYLINDERS_HOME, "libCylinderBalance.so",
    RAM3_CYLINDERS_WANT, RAM3_CYLINDERS_DID, RAM3_CYLINDERS_LOADED, RAM3_CYLINDERS_PAGE_LOG, RAM3_CYLINDERS_READER_LOG,
    "cylinder-balance");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "CylinderBalance", "NBT-Project", sport_page::create<sport_page::BalancePage>, sport_page::destroy};
}
