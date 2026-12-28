// SPDX-License-Identifier: GPL-3.0-only
// the size of the car's tank as chosen in Apps Manager; iDrive only tells the litres in it
#ifndef APPS_TRIP_AND_FUEL_PAGE_TANK_HPP
#define APPS_TRIP_AND_FUEL_PAGE_TANK_HPP
#include <stdio.h>

namespace trip {
struct Tank {
    enum { smallest = 30, largest = 120, usual = 80 };
    int litres;  // 0 without a choice, and the bar then ends at 80

    bool chosen() const { return litres != 0; }
    int full() const { return litres ? litres : int(usual); }

    void load(const char* path) {
        litres = 0;
        FILE* file = fopen(path, "r");
        if (!file) return;
        int size = 0;
        char end = '\n';
        const int fields = fscanf(file, "%3d%c", &size, &end);
        fclose(file);
        if (fields > 0 && end == '\n' && size >= smallest && size <= largest) litres = size;
    }
};
}
#endif
