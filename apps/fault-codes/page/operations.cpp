// SPDX-License-Identifier: GPL-3.0-only
// dispatching operations and publishing only complete results
#include "apps/fault-codes/page/page.hpp"
#include "apps/fault-codes/page/journal.hpp"
#include <string.h>

namespace faults {
void Page::startRead(Kind kind, uint64_t now) {
    if (reader_.running()) {
        journal::say("scan ignored action=%s reason=reader_running op=%llu", kindName(kind),
                     (unsigned long long)reader_.operation.id);
        return;
    }
    memset(&shown_, 0, sizeof shown_);
    overview_ = Overview();
    place_ = Overview::no_row;
    forgetLists();
    permission_.forget();
    const bool started = reader_.start(kind, kNoUnit, now);
    strcpy(read_line_, started ? "Starting ..." : "Could not start the diagnostic reader.");
    journal::launch(reader_.operation, kind, kNoUnit, started);
}

void Page::startClear(uint64_t now) {
    const unsigned unit = place_ >= 0 ? shown_.unit[place_].address : unsigned(kNoUnit);
    const char* blocked = permission_.take(unit, now, reader_.running());
    clear_id_ = 0;
    if (blocked) {
        strcpy(clear_line_, blocked);
        journal::blocked(unit, blocked);
    } else if (!reader_.start(clear_memory, unit, now, permission_.until())) {
        strcpy(clear_line_, "Could not start the diagnostic reader.");
        journal::launch(reader_.operation, clear_memory, unit, false);
    } else {
        permission_.started(unit, now);
        clear_id_ = reader_.operation.id;
        fault_ = -1;
        strcpy(clear_line_, "Starting ...");
        journal::launch(reader_.operation, clear_memory, unit, true);
    }
}

// the driver went to another screen of iDrive: its other pages may need the control units now
void Page::leaveApp(uint64_t now) {
    if (focused_ || now < left_ + absence_ms || !reader_.abandon()) return;
    strcpy(read_line_, "Reading stopped.");
    journal::say("scan stopped op=%llu reason=left_the_page", (unsigned long long)reader_.operation.id);
}

static const char unknown_clear[] = "Clear outcome unknown. Read again before clearing.";

// with the code that a workshop can look up
static void failure(char* message, size_t capacity, const char* what, const char* code) {
    snprintf(message, capacity, "%s (%s).", page_runtime::Said(what).text, code);
}

static void clearOutcome(char* message, size_t capacity, const Result& result) {
    const char* outcome = result.outcome;
    if (!strcmp(outcome, "cleared")) snprintf(message, capacity, "Fault memory cleared.");
    else if (!strcmp(outcome, "unknown") || !strcmp(outcome, "no-reply"))
        snprintf(message, capacity, "%s", unknown_clear);
    else if (!strcmp(outcome, "blocked-late")) snprintf(message, capacity, "Clear not sent: took too long.");
    else if (!strcmp(outcome, "blocked-busy")) snprintf(message, capacity, "Not sent: another app uses the link.");
    else if (!strncmp(outcome, "refused-", 8)) failure(message, capacity, "Clear refused", outcome + 8);
    else if (!strncmp(outcome, "blocked-", 8)) failure(message, capacity, "Clear blocked", outcome + 8);
    else snprintf(message, capacity, "Clear outcome unavailable.");
}

void Page::take(const Operation& operation, const Result& result) {
    if (operation.kind == clear_memory) shown_.replace(result, operation.unit);
    else {
        shown_ = result;
        place_ = Overview::no_row;
        if (result.ending == done) permission_.read(result, reader_.started());
    }
    overview_ = Overview(shown_);
    forgetLists();
}

void Page::apply(ReaderEvent event) {
    const Operation& operation = reader_.operation;
    const Result& result = reader_.result;
    const bool read = operation.kind != clear_memory;
    // the answer to an earlier clear says nothing about the attempt on the screen
    char unseen[sizeof clear_line_];
    char* message = read ? read_line_ : operation.id == clear_id_ ? clear_line_ : unseen;
    const size_t capacity = sizeof read_line_;
    const uint64_t now = page_runtime::now_ms(), elapsed = now > reader_.started() ? now - reader_.started() : 0;
    if (event != result_ready) {
        const bool late = event == timed_out;
        strcpy(message, !read ? unknown_clear : late ? "The reader did not finish in time."
                                                     : "No complete result from the diagnostic reader.");
        journal::unresolved(operation, late ? "page_timeout" : "no_valid_result", elapsed);
        return;
    }
    journal::result(operation, result, elapsed);
    if (!read && *result.outcome) clearOutcome(message, capacity, result);
    else if (result.ending == locked) strcpy(message, "Another app uses the diagnostic link. Try again.");
    else if (result.ending == failed && !strcmp(result.reason, "link"))
        strcpy(message, "The head unit has no link to the other units.");
    else if (result.ending == failed) failure(message, capacity, "Diagnostic operation failed", result.reason);
    else message[0] = 0;
    take(operation, result);
}
}
