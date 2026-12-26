// SPDX-License-Identifier: GPL-3.0-only
// the mean of the last samples of one cylinder; all zero is an empty one
#ifndef APPS_CYLINDER_BALANCE_BALANCE_MEAN_HPP
#define APPS_CYLINDER_BALANCE_BALANCE_MEAN_HPP
#include <stdint.h>

namespace balance {
struct Mean {
    enum { samples = 16 };
    double sample[samples];
    unsigned stored, next;
    uint64_t stamp;

    Mean() : sample(), stored(0), next(0), stamp(0) {}
    void add(double value, uint64_t ms) {
        sample[next] = value;
        next = (next + 1) % samples;
        if (stored < samples) ++stored;
        stamp = ms;
    }
    double value() const {
        double sum = 0;
        for (unsigned i = 0; i < stored; ++i) sum += sample[i];
        return sum / stored;
    }
};
}
#endif
