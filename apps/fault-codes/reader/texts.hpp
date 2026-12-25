// SPDX-License-Identifier: GPL-3.0-only
// names of control units and descriptions of their faults, taken from the text file in one pass
#ifndef FAULTS_TEXTS_HPP
#define FAULTS_TEXTS_HPP

#include "apps/fault-codes/reader/timing.hpp"
#include <map>
#include <string>

namespace faults {

struct Reading {
    unsigned unit;
    Reply reply;
    Reading(unsigned unit, const Reply& reply) : unit(unit), reply(reply) {}
};
typedef std::vector<Reading> Readings;

class Texts {
public:
    Texts() {}
    Texts(const std::string& path, const Readings& readings, Millis deadline_ms);
    std::string name(unsigned unit) const;
    std::string fault(unsigned unit, unsigned code) const;

private:
    typedef std::map<unsigned, std::string> Lines;
    void add(const std::string& line);
    Lines names_, faults_;  // a fault's key is its unit above its three code bytes
};

}

#endif
