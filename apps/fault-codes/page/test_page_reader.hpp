// SPDX-License-Identifier: GPL-3.0-only
// a reader process that answers with the records a test gives it
#ifndef APPS_FAULT_CODES_PAGE_TEST_PAGE_READER_HPP
#define APPS_FAULT_CODES_PAGE_TEST_PAGE_READER_HPP

namespace faults {
Reader::Reader(uint64_t) : operation(), result(), child_(0), started_(0), expired_(false) {}

bool Reader::start(Kind kind, unsigned unit, uint64_t now, uint64_t until) {
    assert(!running() && (kind != clear_memory || (until > now && until <= now + 2000)));
    ++(kind != clear_memory ? fixture::reads : fixture::clears);
    const Operation next = {operation.id + 1, kind, unit, until};
    operation = next;
    fixture::operation = unsigned(next.id);
    fixture::kind = kind;
    fixture::unit = unit;
    started_ = now;
    child_ = 1;
    return true;
}
void Reader::revoke(uint64_t now) {
    fixture::revokes += running() && operation.kind == clear_memory && now <= operation.until + 50;
}
bool Reader::abandon() {
    if (!running() || operation.kind == clear_memory) return false;
    ++fixture::abandoned;
    child_ = 0;
    return true;
}
static FILE* record(const char* text) {
    FILE* file = tmpfile();
    assert(file && fputs(text, file) >= 0);
    rewind(file);
    return file;
}

ReaderEvent Reader::poll(uint64_t) {
    ++fixture::polls;
    if (fixture::next_event != unchanged) {
        child_ = 0;
        const ReaderEvent event = fixture::next_event;
        fixture::next_event = unchanged;
        return event;
    }
    if (!running() || !fixture::result_text) return unchanged;
    child_ = 0;
    FILE* file = record(fixture::result_text);
    fixture::result_text = 0;
    const bool valid = parseResult(file, operation, result);
    fclose(file);
    return valid ? result_ready : invalid_result;
}

bool Reader::progress(Progress& out) const {
    if (!running() || !fixture::progress_text) return false;
    FILE* file = record(fixture::progress_text);
    const bool valid = parseProgress(file, operation.id, out);
    fclose(file);
    return valid;
}
}
#endif
