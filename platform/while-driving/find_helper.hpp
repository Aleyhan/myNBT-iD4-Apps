// SPDX-License-Identifier: GPL-3.0-only
// finds the iDrive object that says which apps stay usable while driving, by its type name and never by an address
#ifndef PLATFORM_WHILE_DRIVING_FIND_HELPER_HPP
#define PLATFORM_WHILE_DRIVING_FIND_HELPER_HPP
#include "platform/while-driving/program_image.hpp"

namespace while_driving {
const unsigned most_functions = 32;

struct Helper {
    uint32_t object, type;               // where the object is, and its type information
    uint32_t table;                      // what its first word holds now
    uint32_t functions[most_functions];  // iDrive's own table, with whatever comes behind its end
    unsigned question;                   // the function that gets asked
};

template<class Memory>
class Finder {
public:
    typedef ProgramImage<Memory> Image;

    // block: Image::block_bytes of room for the search
    Finder(const Memory& memory, uint32_t* block) : memory_(memory), block_(block), image_(memory, block) {}

    // null when the helper is known without doubt, else the step that failed
    const char* find(Helper& helper) {
        if (!image_.open()) return "program";
        const uint32_t name = image_.text("18CSpecialAppsHelper");
        const uint32_t named = name ? image_.word(name, false) : 0;
        if (!named) return "type";
        helper.type = named - 4;
        const uint32_t typed = image_.word(helper.type, true);
        if (!typed) return "table";
        if (!functions(helper, typed + 4)) return "function";
        return object(helper, typed + 4) ? 0 : "object";
    }

private:
    const Memory& memory_;
    uint32_t* const block_;
    Image image_;

    // the function gives its own name to an assertion within its first bytes: push imm32
    bool asks(const uint8_t* code) const {
        const char wanted[] = "getPreventSpeedLock";
        char text[sizeof wanted];
        for (unsigned i = 0; i < 24; ++i) {
            uint32_t address;
            memcpy(&address, code + i + 1, sizeof address);
            if (code[i] == 0x68 && image_.constants().has(address) && memory_.read(address, text, sizeof text) &&
                !memcmp(text, wanted, sizeof text)) return true;
        }
        return false;
    }

    // and the first object it calls is the app, for its name: the fourth function, as HostApp has it
    static bool takes_name(const uint8_t* code, unsigned size) {
        for (unsigned i = 0; i + 3 <= size; ++i) {
            const bool call = code[i] == 0xff && (code[i + 1] & 0xf8) == 0x50 && code[i + 1] != 0x54;
            if (call) return code[i + 2] == 3 * sizeof(uint32_t);
        }
        return false;
    }

    bool functions(Helper& helper, uint32_t table) const {
        uint8_t code[80];
        unsigned found = 0, i = 0;
        if (!memory_.read(table, helper.functions, sizeof helper.functions)) return false;
        for (; i < most_functions && image_.constants().has(helper.functions[i]); ++i) {
            if (!memory_.read(helper.functions[i], code, sizeof code)) return false;
            if (!asks(code)) continue;
            if (!takes_name(code, sizeof code)) return false;
            helper.question = i;
            ++found;
        }
        return found == 1 && i < most_functions;
    }

    // its table, or a copy of it that another plugin made
    bool is_table(uint32_t now, uint32_t table, uint32_t type) const {
        uint32_t head[2];
        if (now == table) return true;
        return !(now & 3) && now >= image_.variables().end && memory_.read(now - 8, head, sizeof head) &&
               !head[0] && head[1] == type;
    }

    // iDrive keeps the object's address in a variable
    bool object(Helper& helper, uint32_t table) {
        const Range variables = image_.variables();
        helper.object = 0;
        for (uint32_t start = variables.start; start < variables.end; start += Image::block_bytes) {
            const uint32_t left = variables.end - start;
            const uint32_t size = left < Image::block_bytes ? left : uint32_t(Image::block_bytes);
            if (!memory_.read(start, block_, size)) return false;
            for (uint32_t i = 0; i < size / 4; ++i) {
                const uint32_t address = block_[i];
                uint32_t now;
                if (address < variables.end || (address & 3) || address == helper.object ||
                    !memory_.read(address, &now, sizeof now) || !is_table(now, table, helper.type)) continue;
                if (helper.object) return false;
                helper.object = address;
                helper.table = now;
            }
        }
        return helper.object != 0;
    }
};
}
#endif
