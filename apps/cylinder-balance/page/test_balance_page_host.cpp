// SPDX-License-Identifier: GPL-3.0-only
// replies through the page: what it asks for, shows and logs
#include "apps/cylinder-balance/page/balance_page.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded", "balance.log",
                                                              "reader.log", "TEST");
using namespace sport_page;

static const char* const n55 = "12 4A30 2 0.00631593 1 0 1\n12 4A31 2 0.00631593 1 0 1\n12 4A32 2 0.00631593 1 0 1\n"
    "12 4A33 2 0.00631593 1 0 1\n12 4A34 2 0.00631593 1 0 1\n12 4A35 2 0.00631593 1 0 1\n-\n-\n-\n";

struct Shown : BalancePage {
    unsigned ids[max_images];
    void draw(uint64_t ms, int rpm, int kmh) {
        const SportData data = {rpm, kmh, 0, 92, 0, SPORT_RPM | SPORT_KMH | SPORT_COOLANT};
        select(data, ids);
        expire(ms);
        select(data, ids);
    }
};

static bool logged(const char* text) {
    char buffer[8192] = {};
    const int fd = open(files.page_log, O_RDONLY);
    assert(fd >= 0 && read(fd, buffer, sizeof buffer - 1) > 0);
    close(fd);
    return strstr(buffer, text) != 0;
}

int main() {
    unlink(files.page_log);
    Shown p;
    p.enter();
    p.draw(1000, 700, 0);
    assert(!p.wantedDids(1000) && !strcmp(p.text(Models::state), "No engine set") && !p.feed(0));
    sport::ChannelScale scales[balance::channels];
    assert(sport::parseChannels(n55, scales, balance::channels));
    p.useChannels(scales);
    p.draw(1000, 700, 0);
    assert(p.wantedDids(1000) == 63 && p.view().fitted == 6);
    p.didReply(0, 200, 5000);
    p.didReply(5, 0xFF38, 5100);
    p.didReply(1, 0x8000, 5200);
    p.draw(5200, 700, 0);
    assert(!strcmp(p.text(Models::values + 1), "1.26") && !strcmp(p.text(Models::values + 6), "-1.26"));
    assert(!strcmp(p.text(Models::values + 2), "-") && logged("channel 1 raw=32768 rejected"));
    p.draw(15300, 700, 0);
    assert(logged("state=7 kind=1 rpm=700 coolant=92 cylinders=126;-;-;-;-;-126;"));
    // a refused cylinder is not asked again during this visit
    p.didRefused(1);
    assert(p.wantedDids(15300) == 61 && logged("channel 1 refused"));
    p.draw(15400, 700, 12);
    assert(!strcmp(p.text(Models::state), "Only at idle") && !strcmp(p.text(Models::values + 1), "-"));
    unsigned empty[max_images];
    p.blank(empty);
    assert(empty[2] == Models::no_bar && !strcmp(p.text(Models::title), ""));
    puts("Cylinder balance page verified");
}
