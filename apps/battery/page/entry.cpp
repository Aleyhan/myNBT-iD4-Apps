// SPDX-License-Identifier: GPL-3.0-only
// the Battery plugin: the Sport page with the battery's screen and its files
#include "apps/battery/page/battery_page.hpp"
#include "apps/battery/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(BATTERY_HOME, "libBattery.so", RAM3_BATTERY_WANT,
    RAM3_BATTERY_DID, RAM3_BATTERY_LOADED, RAM3_BATTERY_PAGE_LOG, RAM3_BATTERY_READER_LOG, "battery");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "Battery", "NBT-Project", sport_page::create<sport_page::BatteryPage>, sport_page::destroy};
}
