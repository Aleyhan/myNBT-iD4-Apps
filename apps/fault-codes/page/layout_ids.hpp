// SPDX-License-Identifier: GPL-3.0-only
// native state, component and model identifiers, the same as in page_layout.py
#ifndef APPS_FAULT_CODES_PAGE_LAYOUT_IDS_HPP
#define APPS_FAULT_CODES_PAGE_LAYOUT_IDS_HPP

#include "apps/fault-codes/page/records.hpp"

namespace faults {
enum { home = 100, unit_screen = 110, confirm_screen = 130, result_screen = 132, detail = 200 };
enum { read_action = 475, search_action = 476, open_action = 470, detail_action = 400, clear_action = 480 };
// one list in row 0 of the first, the unit's and the detail screen, texts in the others
enum { list_row = 0, heading_row = 1, notice_row = 2, read_row = 3, search_row = 4, clear_row = 5, screen_rows = 8 };
enum { first_light = 900, light_images = 55000 };

inline unsigned component(unsigned state, unsigned row) { return 1000 + state * 24 + row; }
inline unsigned model(unsigned state, unsigned row) { return component(state, row) + 10000; }
inline bool isScreen(unsigned state) {
    return state == home || state == unit_screen || state == confirm_screen || state == result_screen ||
           state == detail;
}
}
#endif
