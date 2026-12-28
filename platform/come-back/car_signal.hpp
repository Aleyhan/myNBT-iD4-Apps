// SPDX-License-Identifier: GPL-3.0-only
// one whole number of a car data message such as {"gear":2}, in iDrive's wide characters
#ifndef PLATFORM_COME_BACK_CAR_SIGNAL_HPP
#define PLATFORM_COME_BACK_CAR_SIGNAL_HPP
#include <stdlib.h>
#include <string.h>

namespace come_back {

inline bool read_signal(const unsigned short* message, const char* name, int& number) {
    char text[64], key[24];
    unsigned size = 0;
    while (message && size < sizeof text - 1 && message[size] && message[size] < 128) {
        text[size] = char(message[size]);
        ++size;
    }
    text[size] = 0;
    if (!message || message[size] || strlen(name) + 3 > sizeof key) return false;
    strcpy(key, "\"");
    strcat(strcat(key, name), "\"");
    const char* at = strstr(text, key);
    if (!at) return false;
    at += strlen(key);
    at += strspn(at, " :");
    char* end = 0;
    const long value = strtol(at, &end, 10);
    if (end == at || value < 0 || value > 255) return false;
    number = int(value);
    return true;
}

}
#endif
