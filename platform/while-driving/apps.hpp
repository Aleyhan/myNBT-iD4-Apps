// SPDX-License-Identifier: GPL-3.0-only
// the apps that stay usable while driving, and how iDrive names the app it asks about
#ifndef PLATFORM_WHILE_DRIVING_APPS_HPP
#define PLATFORM_WHILE_DRIVING_APPS_HPP
#include <stdint.h>
#include <string.h>

namespace while_driving {
// iDrive's text class: up to seven characters lie in the object itself, longer ones elsewhere
struct HostText {
    void* allocator;
    union { uint16_t inside[8]; const uint16_t* outside; } characters;
    uint32_t length, capacity;

    bool is(const char* name) const {
        const uint16_t* const text = capacity > 7 ? characters.outside : characters.inside;
        if (!text || length > capacity || length != strlen(name)) return false;
        for (uint32_t i = 0; i < length; ++i) {
            if (text[i] != static_cast<unsigned char>(name[i])) return false;
        }
        return true;
    }
};

// the first functions of iDrive's app object; only the fourth is called
class HostApp {
public:
    virtual void first() = 0;
    virtual void second() = 0;
    virtual void third() = 0;
    virtual const HostText* name() = 0;
};

// one list for all pages: the page that starts first makes it, the others add their name
class Apps {
public:
    bool add(const char* name) {
        if (has(name)) return true;
        const unsigned at = count_;
        if (at == most || strlen(name) >= longest) return false;
        strcpy(names_[at], name);
        __sync_synchronize();  // iDrive may ask on another thread
        count_ = at + 1;
        return true;
    }

    bool allows(const HostText& name) const {
        // CarPlay's own search does not see iDrive's helper once a page has registered here
        if (name.is("NbtAndroidAuto")) return true;
        for (unsigned i = 0; i < count_; ++i) {
            if (name.is(names_[i])) return true;
        }
        return false;
    }

private:
    static const unsigned most = 32, longest = 24;
    char names_[most][longest];
    volatile unsigned count_;

    bool has(const char* name) const {
        for (unsigned i = 0; i < count_; ++i) {
            if (!strcmp(names_[i], name)) return true;
        }
        return false;
    }
};
}
#endif
