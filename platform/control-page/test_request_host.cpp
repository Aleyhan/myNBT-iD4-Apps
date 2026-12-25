// SPDX-License-Identifier: GPL-3.0-only
// tabs, presses, the program's outcome and the words for it
#include "platform/control-page/test_page_host.hpp"

static bool says(ControlPage& page, const char* heading, const char* first, const char* second) {
    shown(page);
    assert(page.texts() == 4 && page.parts() == 2 && page.presses() == 4 && page.part(1) == (*second != 0));
    return !strcmp(page.text(1), heading) && !strcmp(page.text(2), first) && !strcmp(page.text(3), second);
}

static void chosenTab() {
    static ControlPage page;
    visit(page);
    assert(says(page, "Map", "Map 1", ""));
    // a row that this tab lacks, and a press past the icons
    page.press(second_row, 1200);
    page.press(4, 1300);
    assert(!page.task(0) && says(page, "Map", "Map 1", ""));
    page.press(first_row, 1400);
    leave(start(page, "map")[3], "done");
    page.taskEnded(1500, true);
    assert(shown(page) == "Map taken.");
    // the word on a request stays with its own buttons, and a new visit begins with the first tab
    assert(!focus);
    page.press(flap_icon, 1600);
    // the map is still on the screen, so its row means neither a map nor the flap
    page.press(first_row, 1601);
    assert(!page.task(0) && says(page, "Flap", "Open", "Automatic") && focus == 60);
    assert(shown(page) == "Hint" && !focus && !frame[0] && frame[1]);
    // the driver goes back while the list is being drawn: it is not taken for the one that is wanted
    unsigned ids[3];
    page.select(SportData(), ids);
    page.press(map_icon, 1610);
    assert(!page.drawn());
    page.press(first_row, 1611);
    assert(!page.task(0) && says(page, "Map", "Map 1", "") && focus == 60);
    page.press(flap_icon, 1620);
    shown(page);
    page.press(map_icon, 1700);
    assert(says(page, "Map", "Map 1", "") && shown(page) == "Map taken.");
    page.press(flap_icon, 1800);
    shown(page);
    page.press(first_row, 1900);
    start(page, "open");
    page.press(map_icon, 2000);
    assert(shown(page) == "Another request is running.");
    visit(page);
    assert(says(page, "Map", "Map 1", ""));
    page.blank(ids);
    assert(ids[0] == 55000 && ids[1] == 55004 && ids[2] == 55003 && !*page.text(0) && !*page.text(1) && !*page.text(2));
}

static void requests() {
    static ControlPage page;
    visit(page);
    page.press(first_row, 2000);
    const char* const* args = start(page, "map");
    page.taskStarts(9000);
    assert(!strcmp(args[2], "15000"));
    page.press(first_row, 9100);
    leave("another", "done");
    assert(shown(page) == "Sending...");
    leave(args[3], "done");
    page.taskEnded(9500, true);
    assert(shown(page) == "Map taken." && picture == 55000);
    // a car that starts to roll takes a map back, and nothing that may be sent while driving
    page.press(first_row, 10000);
    start(page, "map");
    page.moves(10100);
    assert(page.cancelTask());
    page.taskEnded(10200, false);
    assert(shown(page) == "Not sent.");
    page.press(flap_icon, 10900);
    shown(page);
    page.press(second_row, 11000);
    start(page, "auto");
    page.moves(11100);
    assert(!page.cancelTask());
}

static void failures() {
    static ControlPage page;
    const char* const cases[][2] = {
        {"refused-12", "Not in this tune"}, {"refused-22", "The engine unit refused it now."},
        {"blocked-moving", "Not sent: stop the car first."}, {"unsupported", "Wrong engine"},
        {"unconfirmed", "No clear answer. Check it yourself."}};
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        visitFlap(page);
        page.press(second_row, 2000);
        leave(start(page, "auto")[3], cases[i][0]);
        page.taskEnded(3000, true);
        assert(shown(page) == cases[i][1]);
    }
    page.press(second_row, 4000);
    start(page, "auto");
    page.taskEnded(5000, false);
    assert(shown(page) == "Not sent: another app uses the link.");
    page.enter();
    page.didReply(0, 0x0F191007, 1500);
    page.expire(1600);
    assert(shown(page) == "Hint");
    visit(page);
    page.didReply(0, 0x0F1810, 1500);
    shown(page);
    page.press(first_row, 2000);
    assert(shown(page) == "Wrong engine" && !page.task(0));
    page.enter();
    page.expire(1000);
    page.expire(14000);
    assert(shown(page) == "No answer from the engine.");
}

int main() {
    chosenTab();
    requests();
    failures();
    unlink("outcome.test");
}
