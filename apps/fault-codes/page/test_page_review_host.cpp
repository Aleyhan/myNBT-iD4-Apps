// SPDX-License-Identifier: GPL-3.0-only
// clock steps, unit read credit, motion and the proof of a start
#include "apps/fault-codes/page/test_page_framework.hpp"
#include "apps/fault-codes/page/runtime_paths.hpp"

using namespace faults;

static std::string text(unsigned state, unsigned row) {
    return bmw::models[model(state, row)];
}

static void waitWithTime(size_t queued) {
    for (unsigned i = 0; i < 100 && fixture::queued() < queued; ++i) {
        fixture::advanceTo(fixture::elapsed() + 100);
        usleep(2000);
    }
    assert(fixture::queued() >= queued);
}

static void startupAndPoll(Page& page) {
    page.schedule();
    fixture::wall(9000000);
    assert(!fixture::dispatch() && !fixture::proofs && !bmw::cds[0].object);
    fixture::advanceTo(4000);
    fixture::waitForPost();
    fixture::wall(20000);
    waitWithTime(2);
    assert(fixture::dispatch() && bmw::cds[0].object && bmw::cds[1].object);
    fixture::wall(9000000);
    assert(fixture::dispatch());

    fixture::advanceTo(120999);
    assert(!fixture::dispatch() && !fixture::proofs);
    fixture::advanceTo(121000);
    fixture::waitForPost();
    fixture::wall(20000);
    waitWithTime(2);
    const uint64_t after_due = fixture::elapsed();
    fixture::advanceTo(120999);
    assert(fixture::dispatch() && !fixture::proofs);
    fixture::advanceTo(after_due);
    waitWithTime(2);
    assert(fixture::dispatch() && fixture::proofs == 1);
    fixture::wall(9000000);
    assert(fixture::dispatch() && fixture::proofs == 1);

    bmw::focus(home);
    bmw::press(read_action);
    fixture::wall(20000);
    fixture::result_text = "fault-codes 2\nop 1 read all\nunit 12 incomplete 0 0 FF - Engine\nend done\n";
    waitWithTime(2);
    assert(fixture::dispatch() && !fixture::result_text);
    assert(bmw::lists[model(home, list_row)][0] == "Engine: incomplete answer");
    fixture::wall(9000000);
    const unsigned polls = fixture::polls;
    assert(fixture::dispatch() && fixture::polls == polls);
}

static void stationary() {
    bmw::send(0, "{\"RPMSpeed\":0}");
    bmw::send(1, "{\"speedActual\":0}");
}

#include "apps/fault-codes/page/test_page_credit.hpp"

int main() {
    FILE* library = fopen(FAULTS_LIBRARY, "w");
    assert(library && fputs("page", library) >= 0 && !fclose(library));
    static bmw::IDispatcher dispatcher;
    static bmw::Bundle bundle;
    static Page page(dispatcher, "FaultCodes", bundle, bundle);
    startupAndPoll(page);
    readCredit();
    read(units);
    clearOutcomes();
    page.close();
    // a proven start without an attempt: the page leaves the proof alone
    char folder[160];
    snprintf(folder, sizeof folder, "mkdir -p '%s'", guard_paths.directory);
    FILE* proof = system(folder) ? 0 : fopen(proven_path, "w");
    assert(proof && !fclose(proof) && (!remove(guard_paths.attempt) || page_guard::absent(guard_paths.attempt)));
    static Page again(dispatcher, "FaultCodes", bundle, bundle);
    again.schedule();
    fixture::advanceTo(fixture::elapsed() + 130000);
    usleep(20000);
    while (fixture::dispatch()) {}
    assert(fixture::proofs == 1);
    again.close();
    // a reinstall writes another library: the running page no longer owns the proofs
    assert(stillLoaded());
    FILE* replaced = fopen(FAULTS_LIBRARY, "w");
    assert(replaced && fputs("new page", replaced) >= 0 && !fclose(replaced));
    assert(owner() == faults::replaced && prove());
    // a library that cannot be looked at leaves the proof for a later try
    assert(!remove(FAULTS_LIBRARY) && owner() == unknown && !prove());
}
