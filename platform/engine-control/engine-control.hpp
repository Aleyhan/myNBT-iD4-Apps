// SPDX-License-Identifier: GPL-3.0-only
// one app's requests to the engine unit and the cars they are for; the app defines them once for its page and program
#ifndef PLATFORM_ENGINE_CONTROL_ENGINE_CONTROL_HPP
#define PLATFORM_ENGINE_CONTROL_ENGINE_CONTROL_HPP
#include <stdint.h>

namespace engine_control {
enum { engine_unit = 0x12, second_engine_unit = 0x13 };

struct Command {
    const char* name;      // the program's argument
    unsigned engine;       // the F150 index it is for, 0 for every one of the app
    uint8_t size, echo;    // echo: the bytes of the request a positive answer repeats
    uint8_t bytes[8];
    bool standing;         // only while the car stands still
    unsigned min_rpm;      // only with the engine turning at least this fast
    const char* release;   // the command that ends it; the program repeats this one until it is told to stop
};

struct App {
    const char* client;    // the name at the MOST server
    const char* lock;
    const char* outcome;
    const Command* commands;
    unsigned command_count;
    const unsigned* engines;
    unsigned engine_count;
    unsigned two_units;    // the index of an engine with a second unit that gets every request too, 0 for none
};
extern const App app;

inline const Command* find(const char* name, unsigned engine) {
    for (unsigned i = 0; i < app.command_count; ++i) {
        const Command& c = app.commands[i];
        const char *a = c.name, *b = name;
        while (*a && *a == *b) ++a, ++b;
        if (*a == *b && (!c.engine || !engine || c.engine == engine)) return &c;
    }
    return 0;
}

inline bool supported(unsigned engine) {
    for (unsigned i = 0; i < app.engine_count; ++i)
        if (app.engines[i] == engine) return true;
    return false;
}
}
#endif
