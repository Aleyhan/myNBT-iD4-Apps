// SPDX-License-Identifier: GPL-3.0-only
// the fault reader records consumed by the page
#ifndef APPS_FAULT_CODES_PAGE_RECORDS_HPP
#define APPS_FAULT_CODES_PAGE_RECORDS_HPP

#include "apps/fault-codes/units.hpp"
#include <stdint.h>
#include <stdio.h>

namespace faults {
enum Kind { read_memory, search_units, clear_memory };
enum Status { missing, ok, no_reply, refused, incomplete, busy };
enum Ending { done, locked, failed };
enum Step { waiting_lock, listing, identifying, reading, clearing, rereading };
enum { fault_limit = 64, pool_limit = 512, text_limit = 120, name_limit = 40 };

struct Operation {
    uint64_t id;
    Kind kind;
    unsigned unit;  // kNoUnit: all of them
    uint64_t until;
};

struct Fault {
    char code[7];
    unsigned char status;
    char text[text_limit + 1];
};

// its faults are count entries of the pool from first on
struct UnitResult {
    unsigned address;
    Status state;
    bool identified;
    unsigned first, count, omitted, present;  // present: of all its faults, also those not listed
    unsigned available;                       // the status bits it supports
    char refusal[3], index[7], name[name_limit + 1];
};

struct Result {
    Ending ending;
    char reason[64], outcome[64];
    unsigned units, faults;
    UnitResult unit[kMostUnits];
    Fault fault[pool_limit];

    const UnitResult* find(unsigned address) const;
    // puts another reading of one unit in the place of the one here
    void replace(const Result& other, unsigned address);
};

struct Progress {
    unsigned unit;
    Step step;
    unsigned done, total;
};

const char* kindName(Kind kind);
bool parseResult(FILE* file, const Operation& operation, Result& result);
bool parseProgress(FILE* file, uint64_t id, Progress& progress);
}
#endif
