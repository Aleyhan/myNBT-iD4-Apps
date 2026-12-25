// SPDX-License-Identifier: GPL-3.0-only
// what each screen says: iDrive wraps the rows of its Richtext lists, so whole descriptions are shown
#include "apps/fault-codes/page/page.hpp"
#include "platform/idrive/data_table.hpp"
#include <string.h>

namespace faults {
using page_runtime::Said;
using page_runtime::said_size;
using page_runtime::words;

// whole sentences, as each is a phrase to translate
static const char* plural(unsigned count, const char* one, const char* many) { return count == 1 ? one : many; }

// gap: what stands between the two numbers
static void summary(const Result& result, unsigned place, const char* gap, char* text, size_t capacity) {
    const UnitResult& unit = result.unit[place];
    const unsigned count = unit.count + unit.omitted;
    if (unit.state == refused) {
        snprintf(text, capacity, "%s (%s)", Said("refused to answer").text, unit.refusal);
        return;
    }
    char found[32], present[32];
    snprintf(found, sizeof found, unit.state == incomplete ? plural(count, "%u fault or more", "%u faults or more") :
             plural(count, "%u fault", "%u faults"), count);
    snprintf(present, sizeof present, "%u present", unit.present);
    const char* const words = unit.state == no_reply ? "no reply" : unit.state == busy ? "not read" :
        count ? found : unit.state == ok ? "no faults" : "incomplete answer";
    const bool both = words == found && unit.present;
    snprintf(text, capacity, "%s%s%s", Said(words).text, both ? gap : "", both ? Said(present).text : "");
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

static const char* presence(const Fault& fault) { return fault.status & 1 ? "Present" : "Stored"; }

// the unit and what was found in it
static void named(const Result& result, unsigned place, const char* gap, char* text, size_t capacity) {
    char status[said_size];
    summary(result, place, gap, status, sizeof status);
    snprintf(text, capacity, "%s: %s", Said(result.unit[place].name).text, status);
}

static void withoutFaults(unsigned count, char* text, size_t capacity) {
    char english[48];
    snprintf(english, sizeof english, plural(count, "%u unit without faults", "%u units without faults"), count);
    words().say(english, text, capacity);
}

bool Page::drawHome(unsigned state) {
    char text[said_size] = "";
    Progress progress;
    if (reader_.running() && reader_.operation.kind != clear_memory && reader_.progress(progress))
        progressLine(progress, shown_, text, sizeof text);
    else if (*read_line_) snprintf(text, sizeof text, "%s", read_line_);
    else if (overview_.faulty) {
        const char* const sentence = overview_.partial ?
            plural(overview_.faults, "%u+ fault in %u of %u units", "%u+ faults in %u of %u units") :
            plural(overview_.faults, "%u fault in %u of %u units", "%u faults in %u of %u units");
        snprintf(text, sizeof text, sentence, overview_.faults, overview_.faulty, shown_.units);
    } else if (shown_.units) snprintf(text, sizeof text, "No faults in %u units", overview_.clean);
    if (!row(state, heading_row, Said(text).text, true)) return false;
    if (!button(state, search_row, shown_.units && !reader_.running())) return false;
    if (!listed_) {
        bmw::DataTable<1> rows;
        for (unsigned i = 0; i < overview_.rows; ++i) {
            const int place = overview_.unit(int(i));
            // beside the car a unit with present faults takes two lines
            if (place >= 0) named(shown_, unsigned(place), "\n", text, sizeof text);
            else withoutFaults(overview_.clean, text, sizeof text);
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
    char text[said_size], notice[64] = "";
    words().say("Not read", text, sizeof text);
    bmw::DataTable<1> rows;
    const UnitResult* unit = place_ >= 0 ? &shown_.unit[place_] : 0;
    if (unit) {
        named(shown_, unsigned(place_), ", ", text, sizeof text);
        for (unsigned i = 0; !listed_ && i < unit->count; ++i) {
            const Fault& fault = shown_.fault[unit->first + i];
            char line[2 * said_size];
            snprintf(line, sizeof line, "%s %s. %s", fault.code,
                     fault.text[0] ? fault.text : Said("Description unavailable").text, Said(presence(fault)).text);
            rows.put(i, 0, line);
        }
        if (unit->omitted) snprintf(notice, sizeof notice, "%u of them are not listed.", unit->omitted);
        else if (!clearable(unit->address) && unit->count) strcpy(notice, "Have these cleared by a workshop.");
    } else if (place_ == Overview::clean_row) {
        withoutFaults(overview_.clean, text, sizeof text);
        for (unsigned i = 0, n = 0; !listed_ && i < shown_.units; ++i)
            if (Overview::isClean(shown_, i)) rows.put(n++, 0, Said(shown_.unit[i].name).text);
    }
    if (!listed_ && !drawList(state, rows)) return false;
    const bool clear = unit && unit->state == ok && unit->count && clearable(unit->address);
    return row(state, heading_row, text) && row(state, notice_row, Said(notice).text, true) &&
           button(state, clear_row, clear);
}

bool Page::drawConfirm(unsigned state) {
    return row(state, heading_row, Said(place_ >= 0 ? shown_.unit[place_].name : "No unit").text);
}

bool Page::drawResult(unsigned state) {
    char text[said_size];
    Progress progress;
    const bool own = clear_id_ && reader_.running() && reader_.operation.id == clear_id_;
    if (own && reader_.progress(progress)) progressLine(progress, shown_, text, sizeof text);
    else snprintf(text, sizeof text, "%s", *clear_line_ ? clear_line_ : "No clear request to show.");
    if (!row(state, heading_row, Said(text).text)) return false;
    // the unit is named only under its own verdict
    if (!drawn_[heading_row]) return true;
    text[0] = 0;
    if (place_ >= 0 && !own) named(shown_, unsigned(place_), ", ", text, sizeof text);
    return row(state, notice_row, text, true);
}
}
