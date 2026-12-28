// SPDX-License-Identifier: GPL-3.0-only
// Favorites plugin entry point connecting the Sport page to its QNX files
#include "apps/favorites/page/screen.hpp"
#include "apps/favorites/home.h"
#include "apps/favorites/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(FAV_HOME, "libFavorites.so", RAM3_FAV_WANT,
    RAM3_FAV_DID, RAM3_FAV_LOADED, RAM3_FAV_PAGE_LOG, RAM3_FAV_READER_LOG, "favorites");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "Favorites", "NBT-Project", sport_page::create<sport_page::Favorites>, sport_page::destroy};
}
