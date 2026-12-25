// SPDX-License-Identifier: GPL-3.0-only
// a request that lasts: its end by the driver, by the car and without a word
#include "platform/control-page/test_page_host.hpp"

static void repeated() {
    static ControlPage page;
    visitFlap(page);
    page.press(first_row, 2000);
    const char* const* args = start(page, "open");
    assert(page.taskMs() == 20000);
    leave(args[3], "done");
    assert(shown(page) == "Open." && picture == 55001 && page.taskMs() > 1000000 && !page.cancelTask());
    page.press(map_icon + 9, 3000);
    assert(!page.task(0) && !page.cancelTask());
    // the button that gives the control back ends the program, which sends that itself
    page.press(second_row, 4000);
    assert(page.cancelTask() && !page.task(0) && shown(page) == "Sending...");
    leave(args[3], "released");
    page.taskEnded(5000, true);
    assert(shown(page) == "Auto." && picture == 55000 && !page.cancelTask());
    // the program gave up on an engine unit that fell silent
    page.press(first_row, 6000);
    args = start(page, "open");
    leave(args[3], "done");
    assert(shown(page) == "Open.");
    // told at once, while the program still waits for late answers
    leave(args[3], "released");
    assert(shown(page) == "The car took the control back." && picture == 55000);
    page.taskEnded(9000, true);
    assert(shown(page) == "The car took the control back." && picture == 55000);
    // no word that the control went back, or a refusal of it
    for (unsigned i = 0; i < 2; ++i) {
        page.press(first_row, 10000 + i);
        args = start(page, "open");
        leave(args[3], "done");
        assert(shown(page) == "Open.");
        page.press(second_row, 11000);
        if (i) leave(args[3], "unreleased");
        page.taskEnded(12000, true);
        assert(shown(page) == "No clear answer. Check it yourself." && picture == 55000);
    }
}

// the driver thinks better of it before the program could start
static void brokenOff() {
    static ControlPage page;
    visitFlap(page);
    page.press(first_row, 13000);
    start(page, "open");
    page.press(second_row, 13100);
    assert(page.cancelTask());
    page.taskEnded(13200, false);
    assert(shown(page) == "Not sent.");
    // the same with a program that broke off without a word
    page.press(first_row, 14000);
    start(page, "open");
    page.press(second_row, 14100);
    page.taskEnded(14200, true);
    assert(shown(page) == "No clear answer. Check it yourself.");
}

int main() {
    repeated();
    brokenOff();
    unlink("outcome.test");
}
