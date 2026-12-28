// SPDX-License-Identifier: GPL-3.0-only
// the long bar with its mark and the readings around it
#include "apps/oil-pressure/bars/bars.hpp"
#include "apps/oil-pressure/test_drawn.hpp"

int main() {
    oil::testDrawn(55200);
    puts("Oil pressure bars verified");
}
