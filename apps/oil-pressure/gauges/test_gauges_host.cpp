// SPDX-License-Identifier: GPL-3.0-only
// the dial with its mark and the readings around it
#include "apps/oil-pressure/gauges/gauges.hpp"
#include "apps/oil-pressure/test_drawn.hpp"

int main() {
    oil::testDrawn(55120);
    puts("Oil pressure gauges verified");
}
