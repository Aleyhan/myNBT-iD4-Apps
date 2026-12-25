// SPDX-License-Identifier: GPL-3.0-only
// the outcome a request's program leaves for the page and the words for it
#ifndef PLATFORM_CONTROL_PAGE_OUTCOME_HPP
#define PLATFORM_CONTROL_PAGE_OUTCOME_HPP
#include "platform/control-page/look.hpp"
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

namespace control_page {
// "<id> <outcome>\n"; a record of another run counts as none
inline bool readOutcome(const char* path, const char* id, char* outcome, size_t size) {
    char line[96];
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return false;
    const ssize_t used = read(fd, line, sizeof line - 1);
    close(fd);
    const size_t length = strlen(id);
    if (used <= 0 || line[used - 1] != '\n' || memchr(line, 0, used)) return false;
    line[used - 1] = 0;
    if (strncmp(line, id, length) || line[length] != ' ' || strlen(line + length + 1) >= size) return false;
    strcpy(outcome, line + length + 1);
    return true;
}

inline const char* reason(const char* outcome, const Look& look) {
    static const char* const texts[][2] = {
        {"busy", "Not sent: another app uses the link."},
        {"cancelled", "Not sent."},
        {"late", "Not sent: it took too long."},
        {"no-link", "Not sent: no diagnostic link."},
        {"no-start", "Not sent: no diagnostic link."},
        {"no-answer", "No answer from the engine."},
        {"blocked-moving", "Not sent: stop the car first."},
        {"blocked-speed-unknown", "Not sent: no vehicle speed."},
        {"blocked-engine-off", "Not sent: start the engine first."},
        {"blocked-engine-unknown", "Not sent: no engine speed."},
    };
    if (!strcmp(outcome, "unsupported")) return look.wrong_engine;
    // 11, 12 and 31: the engine unit's software has no such function
    if (!strcmp(outcome, "refused-11") || !strcmp(outcome, "refused-12") || !strcmp(outcome, "refused-31"))
        return look.refused;
    if (!strncmp(outcome, "refused-", 8)) return "The engine unit refused it now.";
    for (unsigned i = 0; i < sizeof texts / sizeof texts[0]; ++i)
        if (!strcmp(outcome, texts[i][0])) return texts[i][1];
    return "No clear answer. Check it yourself.";
}
}
#endif
