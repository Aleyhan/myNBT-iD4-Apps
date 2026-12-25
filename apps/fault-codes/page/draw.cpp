// SPDX-License-Identifier: GPL-3.0-only
// what each screen says: iDrive wraps the rows of its Richtext lists, so whole descriptions are shown
#include "apps/fault-codes/page/page.hpp"
#include "platform/idrive/data_table.hpp"
#include <string.h>

namespace faults {
static const char* plural(unsigned count, const char* one, const char* many) { return count == 1 ? one : many; }

static void summary(const Result& result, unsigned place, char* text, size_t capacity) {
    const UnitResult& unit = result.unit[place];
    const unsigned count = unit.count + unit.omitted;
    switch (unit.state) {
    case no_reply: snprintf(text, capacity, "no reply"); return;
    case refused: snprintf(text, capacity, "refused to answer (%s)", unit.refusal); return;
    case busy: snprintf(text, capacity, "not read"); return;
    default: break;
    }
    if (!count) snprintf(text, capacity, unit.state == ok ? "no faults" : "incomplete answer");
    else {
        const int used = snprintf(text, capacity, "%u %s%s", count, plural(count, "fault", "faults"),
                                  unit.state == incomplete ? " or more" : "");
        if (unit.present && size_t(used) < capacity)
            snprintf(text + used, capacity - used, ", %u present", unit.present);
    }
}

static void progressLine(const Progress& progress, const Result& result, char* text, size_t capacity) {
    static const char* const steps[] = {
        "Waiting for the diagnostic link ...", "Asking the car for its control units ...", "", "", "Clearing ...",
        "Reading again ..."
    };
    if (progress.step != reading && progress.step != identifying) snprintf(text, capacity, "%s", steps[progress.step]);
    else if (progress.total) snprintf(text, capacity, "Reading %u of %u ...", progress.done + 1, progress.total);
    else snprintf(text, capacity, result.units ? "Reading again ..." : "Reading ...");
}

static const char* description(const Fault& fault) { return fault.text[0] ? fault.text : "Description unavailable"; }
static const char* presence(const Fault& fault) { return fault.status & 1 ? "Present" : "Stored"; }

bool Page::drawHome(unsigned state) {
    char text[160] = "";
    Progress progress;
    if (reader_.running() && reader_.operation.kind != clear_memory && reader_.progress(progress))
        progressLine(progress, shown_, text, sizeof text);
    else if (*read_line_) snprintf(text, sizeof text, "%s", read_line_);
    else if (overview_.faulty) {
        snprintf(text, sizeof text, "%u%s %s in %u of %u units", overview_.faults, overview_.partial ? "+" : "",
                 plural(overview_.faults, "fault", "faults"), overview_.faulty, shown_.units);
    } else if (shown_.units) snprintf(text, sizeof text, "No faults in %u units", overview_.clean);
    if (!row(state, heading_row, text, true)) return false;
    if (!button(state, search_row, shown_.units && !reader_.running())) return false;
    if (!listed_) {
        bmw::DataTable<1> rows;
        for (unsigned i = 0; i < overview_.rows; ++i) {
            const int place = overview_.unit(int(i));
            char status[64];
            if (place >= 0) summary(shown_, unsigned(place), status, sizeof status);
            // beside the car a unit with present faults takes two lines, broken after its count
            char* comma = place >= 0 ? strstr(status, ", ") : 0;
            if (comma) comma[0] = '\n', memmove(comma + 1, comma + 2, strlen(comma + 1));
            if (place >= 0) snprintf(text, sizeof text, "%s: %s", shown_.unit[place].name, status);
            else snprintf(text, sizeof text, "%u %s without faults", overview_.clean,
                          plural(overview_.clean, "unit", "units"));
            rows.put(i, 0, text);
        }
        if (!drawList(state, rows)) return false;
    }
    return drawLights();
}

bool Page::drawLights() {
    Light shown[zones];
    light(shown_, shown);
    for (unsigned i = 0; i < zones; ++i) {
        if (lit_[i] == int(shown[i])) continue;
        bool ok = false;
        if (!send(first_light + i, bmw::ImageID(light_images + shown[i]), ok)) return false;
        lit_[i] = ok ? int(shown[i]) : -1;
    }
    return true;
}

bool Page::drawUnit(unsigned state) {
    char text[160] = "Not read", notice[160] = "", status[64];
    bmw::DataTable<1> rows;
    const UnitResult* unit = place_ >= 0 ? &shown_.unit[place_] : 0;
    if (unit) {
        summary(shown_, unsigned(place_), status, sizeof status);
        snprintf(text, sizeof text, "%s: %s", unit->name, status);
        for (unsigned i = 0; !listed_ && i < unit->count; ++i) {
            const Fault& fault = shown_.fault[unit->first + i];
            char line[160];
            snprintf(line, sizeof line, "%s %s. %s", fault.code, description(fault), presence(fault));
            rows.put(i, 0, line);
        }
        if (unit->omitted) snprintf(notice, sizeof notice, "%u of them are not listed.", unit->omitted);
        else if (!clearable(unit->address) && unit->count) strcpy(notice, "Have these cleared by a workshop.");
    } else if (place_ == Overview::clean_row) {
        snprintf(text, sizeof text, "%u %s without faults", overview_.clean, plural(overview_.clean, "unit", "units"));
        for (unsigned i = 0, n = 0; !listed_ && i < shown_.units; ++i)
            if (Overview::isClean(shown_, i)) rows.put(n++, 0, shown_.unit[i].name);
    }
    if (!listed_ && !drawList(state, rows)) return false;
    const bool clear = unit && unit->state == ok && unit->count && clearable(unit->address);
    return row(state, heading_row, text) && row(state, notice_row, notice, true) && button(state, clear_row, clear);
}

bool Page::drawConfirm(unsigned state) {
    return row(state, heading_row, place_ >= 0 ? shown_.unit[place_].name : "No unit");
}

bool Page::drawResult(unsigned state) {
    char text[160], status[64] = "";
    Progress progress;
    const bool own = clear_id_ && reader_.running() && reader_.operation.id == clear_id_;
    if (own && reader_.progress(progress)) progressLine(progress, shown_, text, sizeof text);
    else snprintf(text, sizeof text, "%s", *clear_line_ ? clear_line_ : "No clear request to show.");
    if (!row(state, heading_row, text)) return false;
    // the unit is named only under its own verdict
    if (!drawn_[heading_row]) return true;
    if (place_ >= 0 && !own) summary(shown_, unsigned(place_), status, sizeof status);
    if (*status) snprintf(text, sizeof text, "%s: %s", shown_.unit[place_].name, status);
    else text[0] = 0;
    return row(state, notice_row, text, true);
}
}
