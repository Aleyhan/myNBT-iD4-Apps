// SPDX-License-Identifier: GPL-3.0-only
// one search per start of the head unit: the first page leaves a record on the RAM disk, the others follow it
#ifndef PLATFORM_WHILE_DRIVING_RECORD_HPP
#define PLATFORM_WHILE_DRIVING_RECORD_HPP
#include "platform/while-driving/apps.hpp"
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

namespace while_driving {
struct Files {
    const char *setting, *record;
};

typedef void (*Log)(const char* message);
typedef const char* (*Register)(Apps*& apps);  // null when iDrive asks us from now on, else the step that failed

// format 1: the process iDrive runs as and where its list is, 0 without one
inline bool write_record(const char* path, int flags, int process, const Apps* apps) {
    char line[64];
    const int size = snprintf(line, sizeof line, "1 %d %lx\n", process, reinterpret_cast<unsigned long>(apps));
    const int file = open(path, O_WRONLY | flags, 0644);
    if (file < 0) return false;
    const bool written = write(file, line, size) == size;
    return close(file) == 0 && written;
}

inline Apps* read_record(const char* path, int process) {
    char line[64];
    const int file = open(path, O_RDONLY);
    if (file < 0) return 0;
    const int size = read(file, line, sizeof line - 1);
    close(file);
    line[size > 0 ? size : 0] = 0;
    int owner = 0;
    unsigned long apps = 0;
    char end = 0;
    const bool whole = sscanf(line, "1 %d %lx%c", &owner, &apps, &end) == 3 && end == '\n';
    return whole && owner == process ? reinterpret_cast<Apps*>(apps) : 0;
}

// a record of another process means iDrive was restarted: a fault in here can end it only once
inline void allow(const Files& files, int process, Register register_answer, const char* name, Log log) {
    if (access(files.setting, F_OK) != 0) return;
    if (access(files.record, F_OK) == 0) {
        Apps* const apps = read_record(files.record, process);
        log(apps && apps->add(name) ? "while driving: usable" : "while driving: locked, see the first page's log");
        return;
    }
    // written before the search, so an interrupted one is not repeated
    if (!write_record(files.record, O_CREAT | O_EXCL, process, 0)) return log("while driving: no record, left alone");
    Apps* apps = 0;
    const char* const failed = register_answer(apps);
    if (failed) {
        char line[80];
        snprintf(line, sizeof line, "while driving: iDrive left alone, stopped at %s", failed);
        return log(line);
    }
    apps->add(name);
    write_record(files.record, O_TRUNC, process, apps);
    log("while driving: usable, iDrive asks this page");
}
}
#endif
