// SPDX-License-Identifier: GPL-3.0-only
// one pass over "A <unit>|<name>" and "C <unit>[,<unit>] <code>|<text>"
#include "apps/fault-codes/reader/texts.hpp"
#include <fstream>
#include <stdio.h>
#include <stdlib.h>

namespace faults {
namespace {

enum { kTextBytes = 120, kNameBytes = 40 };

unsigned key(unsigned unit, unsigned code) { return (unit << 24) | code; }

bool hex(const std::string& token, size_t width, unsigned& value) {
    if (token.size() != width || token.find_first_not_of("0123456789ABCDEFabcdef") != std::string::npos) return false;
    value = strtoul(token.c_str(), NULL, 16);
    return true;
}

std::string printable(std::string text, size_t limit) {
    if (!text.empty() && text[text.size() - 1] == '\r') text.resize(text.size() - 1);
    if (text.size() > limit) text.resize(limit);
    for (size_t i = 0; i < text.size(); ++i)
        if (text[i] < 32 || text[i] > 126) text[i] = ' ';
    return text;
}

}

Texts::Texts(const std::string& path, const Readings& readings, Millis deadline_ms) {
    for (size_t i = 0; i < readings.size(); ++i) {
        const std::vector<Fault>& faults = readings[i].reply.faults;
        for (size_t k = 0; k < faults.size(); ++k) faults_[key(readings[i].unit, faults[k].code)] = "";
    }
    std::ifstream file(path.c_str());
    std::string line;
    while (nowMs() < deadline_ms && std::getline(file, line)) add(line);
}

void Texts::add(const std::string& line) {
    const size_t bar = line.find('|');
    if (bar == std::string::npos || bar < 4 || line[1] != ' ') return;
    unsigned unit, code;
    const std::string text = line.substr(bar + 1);
    if (line[0] == 'A' && hex(line.substr(2, bar - 2), 2, unit)) names_[unit] = printable(text, kNameBytes);
    const size_t space = line.find(' ', 2);
    if (line[0] != 'C' || space == std::string::npos || space > bar ||
        !hex(line.substr(space + 1, bar - space - 1), 6, code)) return;
    for (size_t at = 2; at + 2 <= space; at += 3) {
        if (!hex(line.substr(at, 2), 2, unit) || (at + 2 < space && line[at + 2] != ',')) return;
        const Lines::iterator found = faults_.find(key(unit, code));
        if (found != faults_.end() && found->second.empty()) found->second = printable(text, kTextBytes);
    }
}

std::string Texts::name(unsigned unit) const {
    const Lines::const_iterator found = names_.find(unit);
    if (found != names_.end() && !found->second.empty()) return found->second;
    char text[16];
    snprintf(text, sizeof text, "Unit %02X", unit);
    return text;
}

std::string Texts::fault(unsigned unit, unsigned code) const {
    const Lines::const_iterator found = faults_.find(key(unit, code));
    return found == faults_.end() ? "" : found->second;
}

}
