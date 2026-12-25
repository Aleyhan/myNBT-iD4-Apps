// SPDX-License-Identifier: GPL-3.0-only
// UTF-8 as the UTF-16 that iDrive draws
#ifndef PLATFORM_IDRIVE_WIDE_TEXT_HPP
#define PLATFORM_IDRIVE_WIDE_TEXT_HPP

namespace page_runtime {
// the next character, of at most three bytes; 0 at the end or at a damaged one
inline unsigned character(const char*& text) {
    const unsigned char* const at = reinterpret_cast<const unsigned char*>(text);
    const unsigned more = *at < 0x80 ? 0 : *at < 0xE0 ? 1 : 2;
    if (!*at || (*at >= 0x80 && *at < 0xC2) || *at >= 0xF0) return 0;
    unsigned code = more ? *at & (0x3F >> more) : *at;
    for (unsigned i = 1; i <= more; ++i) {
        if ((at[i] & 0xC0) != 0x80) return 0;
        code = code << 6 | (at[i] & 0x3F);
    }
    if ((more == 2 && code < 0x800) || (code >= 0xD800 && code < 0xE000)) return 0;
    text += more + 1;
    return code;
}

inline bool valid(const char* text) {
    while (character(text)) {}
    return !*text;
}

inline bool ascii(const char* text) {
    while (*text) if (*text++ & 0x80) return false;
    return true;
}

// ends before a character that was cut off
template<unsigned size> struct Wide {
    unsigned short text[size];
    explicit Wide(const char* utf8) {
        unsigned length = 0;
        while (length + 1 < size) {
            const unsigned code = character(utf8);
            if (!code) break;
            text[length++] = static_cast<unsigned short>(code);
        }
        text[length] = 0;
    }
};
}
#endif
