// SPDX-License-Identifier: GPL-3.0-only
// what an app gives its control page: its tabs with their buttons and the words around them
#ifndef PLATFORM_CONTROL_PAGE_LOOK_HPP
#define PLATFORM_CONTROL_PAGE_LOOK_HPP
#include "platform/engine-control/engine-control.hpp"

namespace control_page {
enum { most_rows = 4 };

struct Button {
    const char* command;   // of engine_control::app
    const char* label;
    const char* accepted;  // shown once the engine unit has taken it
    int picture;           // the picture from then on, -1 to leave it
};

// what one icon shows; a page with a single tab has none
struct Tab {
    const char* heading;
    const Button* button;
    unsigned buttons;
};

struct Look {
    const Tab* tab;
    unsigned tabs;
    unsigned first_picture;  // three of them, then the two frames of an icon
    const char* program;
    const char* hint;          // before the first press
    const char* wrong_engine;
    const char* refused;       // the engine unit does not know the request
};
}
#endif
