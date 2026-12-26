// SPDX-License-Identifier: GPL-3.0-only
// the Oil pressure plugin: the Sport page with its gauge and its files
#include "apps/oil-pressure/page/pressure_page.hpp"
#include "apps/oil-pressure/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(OIL_PRESSURE_HOME, "libOilPressure.so",
    RAM3_OIL_PRESSURE_WANT, RAM3_OIL_PRESSURE_DID, RAM3_OIL_PRESSURE_LOADED, RAM3_OIL_PRESSURE_PAGE_LOG,
    RAM3_OIL_PRESSURE_READER_LOG, "oil-pressure");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "OilPressure", "NBT-Project", sport_page::create<sport_page::PressurePage>, sport_page::destroy};
}
