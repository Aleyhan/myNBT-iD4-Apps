// SPDX-License-Identifier: GPL-3.0-only
// which image each slice of a glow in section shows; panel/cutaway.py draws them in this order
#ifndef PLATFORM_SPORT_PAGE_CUTAWAY_HPP
#define PLATFORM_SPORT_PAGE_CUTAWAY_HPP

namespace sport_page {
namespace cutaway {
enum { slices = 6, steps = 4, count = slices * steps, states = steps + 2 };

// how much of a picture that is full at a value glows; a little is never drawn as nothing
inline unsigned lit(int value, bool valid, unsigned full, unsigned out_of = count) {
    if (!valid || value <= 0) return 0;
    if (unsigned(value) >= full) return out_of;
    const unsigned level = (value * out_of + full / 2) / full;
    return level ? level : 1;
}

// slices from the end that fills first: dark, the front on each of its steps, or all lit with the front further on
inline unsigned image(unsigned base, unsigned slice, unsigned level) {
    const unsigned before = slice * steps, own = level <= before ? 0 : level - before;
    return base + slice * states + (own > steps ? steps + 1 : own);
}
}
}
#endif
