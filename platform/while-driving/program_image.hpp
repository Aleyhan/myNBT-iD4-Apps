// SPDX-License-Identifier: GPL-3.0-only
// the program this process runs as: its constants, searched for a text or a value, and its variables
#ifndef PLATFORM_WHILE_DRIVING_PROGRAM_IMAGE_HPP
#define PLATFORM_WHILE_DRIVING_PROGRAM_IMAGE_HPP
#include <stdint.h>
#include <string.h>

namespace while_driving {
struct Range {
    uint32_t start, end;
    bool has(uint32_t address) const { return address >= start && address < end; }
};

// Memory: bool read(uint32_t address, void* to, uint32_t size) const, false when any of it is not readable
template<class Memory>
class ProgramImage {
public:
    static const uint32_t block_bytes = 64 * 1024;

    // block: block_bytes of room for the search
    ProgramImage(const Memory& memory, uint32_t* block) : memory_(memory), block_(block) {}

    const Range& constants() const { return constants_; }
    const Range& variables() const { return variables_; }

    // the two loaded parts of an ELF program at the address where QNX puts every program
    bool open() {
        const uint32_t base = 0x08048000, loaded = 1, writable = 2;
        uint8_t header[52];
        uint32_t part[8], parts;
        if (!memory_.read(base, header, sizeof header) || memcmp(header, "\177ELF\1\1", 6)) return false;
        memcpy(&parts, header + 28, sizeof parts);
        constants_.start = constants_.end = variables_.start = variables_.end = 0;
        for (unsigned i = 0; i < header[44]; ++i) {
            if (!memory_.read(base + parts + i * sizeof part, part, sizeof part)) return false;
            if (part[0] != loaded) continue;
            Range& range = part[6] & writable ? variables_ : constants_;
            if (range.end || (part[2] & 3) || part[2] + part[5] < part[2]) return false;
            range.start = part[2];
            range.end = part[2] + (part[5] & ~3u);
        }
        return constants_.end && variables_.start >= constants_.end;
    }

    // the constants searched for lie at the end of the program, so both searches go backwards; 0 when not there
    uint32_t text(const char* wanted) {
        const uint32_t size = strlen(wanted) + 1;
        const char* const bytes = reinterpret_cast<const char*>(block_);
        for (uint32_t end = constants_.end; end > constants_.start + size;) {
            const uint32_t start = block_before(end);
            if (!memory_.read(start, block_, end - start)) return 0;
            for (uint32_t i = 0; i + size <= end - start; ++i) {
                if (bytes[i] == *wanted && !memcmp(bytes + i, wanted, size)) return start + i;
            }
            if (start == constants_.start) return 0;
            end = start + ((size + 3) & ~3u);
        }
        return 0;
    }

    // after_zero: only right behind a zero, as at the start of a table of functions
    uint32_t word(uint32_t value, bool after_zero) {
        for (uint32_t end = constants_.end; end > constants_.start + 4;) {
            const uint32_t start = block_before(end);
            if (!memory_.read(start, block_, end - start)) return 0;
            for (uint32_t i = (end - start) / 4 - 1; i; --i) {
                if (block_[i] == value && !(after_zero && block_[i - 1])) return start + i * 4;
            }
            if (start == constants_.start) return 0;
            end = start + 4;
        }
        return 0;
    }

private:
    const Memory& memory_;
    uint32_t* const block_;
    Range constants_, variables_;

    uint32_t block_before(uint32_t end) const {
        return end - constants_.start > block_bytes ? end - block_bytes : constants_.start;
    }
};
}
#endif
