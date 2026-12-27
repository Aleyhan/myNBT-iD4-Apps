// SPDX-License-Identifier: GPL-3.0-only
// the search for iDrive's helper, in a made-up program: found when all fits, and nothing otherwise
#include "platform/while-driving/find_helper.hpp"
#include <assert.h>
#include <vector>

using namespace while_driving;

namespace {
const uint32_t code = 0x08048000, code_bytes = 0x30000, data = 0x08080000, data_bytes = 0x20000;
const uint32_t heap = 0x09000000;
const uint32_t type_name = code + 0x20001, type = code + 0x20020, table = code + 0x20048;
const uint32_t question_name = code + 0x20100, function = code + 0x1000;
const uint32_t variable = data + 0x18004, object = heap + 0x40;

struct Part {
    uint32_t start;
    std::vector<uint8_t> bytes;
    Part(uint32_t at, uint32_t size) : start(at), bytes(size) {}
};

struct Memory {
    std::vector<Part> parts;

    bool read(uint32_t address, void* to, uint32_t size) const {
        for (unsigned i = 0; i < parts.size(); ++i) {
            const Part& part = parts[i];
            if (address < part.start || address - part.start + uint64_t(size) > part.bytes.size()) continue;
            memcpy(to, &part.bytes[address - part.start], size);
            return true;
        }
        return false;
    }
    void write(uint32_t address, const void* from, uint32_t size) {
        for (unsigned i = 0; i < parts.size(); ++i) {
            Part& part = parts[i];
            if (address < part.start || address - part.start >= part.bytes.size()) continue;
            memcpy(&part.bytes[address - part.start], from, size);
            return;
        }
        assert(false);
    }
    void word(uint32_t address, uint32_t value) { write(address, &value, sizeof value); }
};

// function i: some bytes, then push imm32
void add_function(Memory& memory, unsigned i, uint32_t pushed) {
    const uint32_t at = function + i * 128;
    const uint8_t push = 0x68;
    memory.write(at + 22, &push, 1);
    memory.word(at + 23, pushed);
    memory.write(at + 58, "\377\120\14", 3);  // call [eax + 12]
    memory.word(table + i * 4, at);
}

Memory program() {
    Memory memory;
    memory.parts.push_back(Part(code, code_bytes));
    memory.parts.push_back(Part(data, data_bytes));
    memory.parts.push_back(Part(heap, 0x1000));
    memory.write(code, "\177ELF\1\1", 6);
    memory.word(code + 28, 52);
    memory.word(code + 44, 2);
    const uint32_t parts[][8] = {{1, 0, code, 0, code_bytes, code_bytes, 5, 0x1000},
                                 {1, 0, data, 0, 0x100, data_bytes, 6, 0x1000}};
    memory.write(code + 52, parts, sizeof parts);
    memory.write(type_name, "18CSpecialAppsHelper", 21);
    memory.write(question_name, "getPreventSpeedLock", 20);
    memory.word(type + 4, type_name);
    memory.word(table - 4, type);
    for (unsigned i = 0; i < 5; ++i) add_function(memory, i, i == 3 ? question_name : type_name);
    memory.word(table + 5 * 4, 0x12345678);
    memory.word(variable, object);
    memory.word(object, table);
    return memory;
}

const char* find(const Memory& memory, Helper& helper) {
    std::vector<uint32_t> block(ProgramImage<Memory>::block_bytes / 4);
    return Finder<Memory>(memory, &block[0]).find(helper);
}

bool stops(const Memory& memory, const char* step) {
    Helper helper;
    const char* const failed = find(memory, helper);
    return failed && !strcmp(failed, step);
}

void finds_the_helper() {
    Memory memory = program();
    memory.word(data + 8, object);  // a second variable may point at the same object
    Helper helper;
    assert(!find(memory, helper));
    assert(helper.object == object && helper.type == type && helper.table == table);
    assert(helper.question == 3 && helper.functions[4] == function + 4 * 128);
    assert(helper.functions[5] == 0x12345678);  // what lies behind the table stays there
}

void finds_it_behind_the_table_of_another_plugin() {
    Memory memory = program();
    const uint32_t copy = heap + 0x208;
    memory.word(copy - 4, type);
    memory.word(copy, heap + 0x800);
    memory.word(object, copy);
    Helper helper;
    assert(!find(memory, helper) && helper.table == copy);
    assert(helper.functions[3] == function + 3 * 128);  // iDrive's own, not the plugin's
}

void leaves_everything_else_alone() {
    Memory memory = program();
    memory.write(code, "MZ", 2);
    assert(stops(memory, "program"));
    memory = program();
    memory.write(type_name, "18CSpecialAppsHelpes", 21);
    assert(stops(memory, "type"));
    memory = program();
    memory.word(table - 8, 1);
    assert(stops(memory, "table"));
    memory = program();
    memory.write(question_name, "getSomethingElse123", 20);
    assert(stops(memory, "function"));
    memory = program();
    memory.write(function + 3 * 128 + 60, "\20", 1);              // another function of the app,
    memory.write(function + 3 * 128 + 70, "\377\120\14", 3);    // then the fourth one of something else
    assert(stops(memory, "function"));
    memory = program();
    add_function(memory, 1, question_name);  // two functions with that name
    assert(stops(memory, "function"));
    memory = program();
    for (unsigned i = 0; i <= most_functions; ++i) add_function(memory, i, i == 3 ? question_name : type_name);
    assert(stops(memory, "function"));
    memory = program();
    memory.word(variable, 0);
    assert(stops(memory, "object"));
    memory = program();
    memory.word(variable, 0x7f000000);  // no memory there
    assert(stops(memory, "object"));
    memory = program();
    memory.word(data, heap + 0x100);  // a second object of the same class
    memory.word(heap + 0x100, table);
    assert(stops(memory, "object"));
}
}

int main() {
    finds_the_helper();
    finds_it_behind_the_table_of_another_plugin();
    leaves_everything_else_alone();
}
