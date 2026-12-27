// SPDX-License-Identifier: GPL-3.0-only
// keeps our apps usable while driving in countries where iDrive locks added apps, when the Apps Manager's option is on
#ifndef PLATFORM_WHILE_DRIVING_WHILE_DRIVING_HPP
#define PLATFORM_WHILE_DRIVING_WHILE_DRIVING_HPP
#include "platform/idrive/ram_files.h"
#include "platform/while-driving/record.hpp"
#ifdef __QNX__
#include "platform/while-driving/find_helper.hpp"
#include <dlfcn.h>
#include <stdlib.h>
#include <x86/smpxchg.h>
#endif

namespace while_driving {
const Files files = {"/var/opt/hmi/data/rw/nbt-apps-while-driving", RAM3_APPS_WHILE_DRIVING};

#ifdef __QNX__
// this process, read through the system: an address without memory is an error and not a fault
class ProcessMemory {
public:
    ProcessMemory() : file_(open("/proc/self/as", O_RDONLY | O_LARGEFILE)) {}
    ~ProcessMemory() { if (file_ >= 0) close(file_); }
    bool read(uint32_t address, void* to, uint32_t size) const {
        // one call ends where a mapping ends, also when the next one goes on from there
        for (uint32_t done = 0; done < size;) {
            const ssize_t got = pread64(file_, static_cast<char*>(to) + done, size - done, off64_t(address) + done);
            if (got <= 0) return false;
            done += got;
        }
        return true;
    }

private:
    const int file_;
    ProcessMemory(const ProcessMemory&);
    ProcessMemory& operator=(const ProcessMemory&);
};

typedef bool (*Question)(void* helper, HostApp* app);

// stays for as long as iDrive runs
struct Answer {
    Apps apps;
    Question idrive;
    uint32_t table[2 + most_functions];
};
inline Answer& own() {
    static Answer one;
    return one;
}

inline bool answer(void* helper, HostApp* app) {
    const HostText* const name = app ? app->name() : 0;
    return (name && own().apps.allows(*name)) || own().idrive(helper, app);
}

// iDrive may close the library of a page, but the answer has to stay
inline bool stay() {
    Dl_info library;
    return dladdr(reinterpret_cast<void*>(&answer), &library) &&
           dlopen(library.dli_fname, RTLD_NOW | RTLD_NOLOAD | RTLD_NODELETE);
}

inline const char* register_answer(Apps*& apps) {
    typedef Finder<ProcessMemory> Search;
    uint32_t* const block = static_cast<uint32_t*>(malloc(Search::Image::block_bytes));
    if (!block) return "memory";
    const ProcessMemory memory;
    Helper helper;
    const char* const failed = Search(memory, block).find(helper);
    free(block);
    if (failed) return failed;
    if (!stay()) return "library";
    Answer& mine = own();
    mine.idrive = reinterpret_cast<Question>(helper.functions[helper.question]);
    mine.table[1] = helper.type;
    memcpy(mine.table + 2, helper.functions, sizeof helper.functions);
    mine.table[2 + helper.question] = reinterpret_cast<uint32_t>(&answer);
    apps = &mine.apps;
    volatile unsigned* const first = reinterpret_cast<unsigned*>(helper.object);
    const uint32_t table = reinterpret_cast<uint32_t>(mine.table + 2);
    return unsigned(_smp_cmpxchg(first, helper.table, table)) == helper.table ? 0 : "change";
}

// before the page's object exists: iDrive asks once for each app, right after it was made
inline void allow(const char* name, Log log) { allow(files, getpid(), register_answer, name, log); }
#else
inline void allow(const char*, Log) {}
#endif
}
#endif
