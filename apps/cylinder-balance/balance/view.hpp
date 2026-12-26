// SPDX-License-Identifier: GPL-3.0-only
// what the page draws: one reading per cylinder and why there may be none
#ifndef APPS_CYLINDER_BALANCE_BALANCE_VIEW_HPP
#define APPS_CYLINDER_BALANCE_BALANCE_VIEW_HPP

namespace balance {
enum { places = 8 };

struct Value {
    int number;
    bool valid;
};

// what iDrive itself reports
struct Car {
    Value rpm, kmh, coolant;
};

// the fuel a diesel adds to a cylinder, or how unevenly a cylinder turns a petrol engine, in either maker's unit
enum Kind { correction, per_second, microseconds };

struct View {
    enum State { nothing, unset, waiting, uncounted, off, away, cold, idle, states };
    State state;
    Kind kind;
    unsigned fitted;       // cylinders of the engine, 0 until it is known
    unsigned range;        // what the ends of the bars stand for
    Value cylinder[places];  // the mean in hundredths, from cylinder 1 on
    Car car;

    // the cylinder whose reading is farthest from zero, or -1
    int farthest() const {
        int found = -1;
        for (unsigned i = 0; i < fitted; ++i)
            if (cylinder[i].valid && (found < 0 || size(i) > size(found))) found = int(i);
        return found;
    }
    int size(unsigned i) const { return cylinder[i].number < 0 ? -cylinder[i].number : cylinder[i].number; }
};
}
#endif
