// SPDX-License-Identifier: GPL-3.0-only
// a language file: whole phrases, phrases with numbers, damaged files and the letters iDrive gets
#include "platform/idrive/words.hpp"
#include <assert.h>

namespace bmw {
class IDispatcher {};
class Bundle {};
static char narrow[64];
static unsigned short wide[64];
template<class T> BasicString<T>::BasicString(const T* text) : characters_(const_cast<T*>(text)) {}
template<class T> BasicString<T>::~BasicString() {}
PluginApp::PluginApp(IDispatcher&, BasicString<char>, const Bundle&, const Bundle&) {}
PluginApp::~PluginApp() {}
bool PluginApp::updateModel(unsigned, const char* text) {
    snprintf(narrow, sizeof narrow, "%s", text);
    return true;
}
bool PluginApp::updateModel(unsigned, const BasicString<unsigned short>& text) {
    narrow[0] = 0;
    memcpy(wide, text.data(), sizeof wide);
    return true;
}
}

static void install(const char* text, size_t size) {
    FILE* file = fopen("language", "wb");
    assert(file && fwrite(text, 1, size, file) == size && !fclose(file));
    page_runtime::words().load(".");
}
static void install(const char* text) { install(text, strlen(text)); }

static bool says(const char* english, const char* expected) {
    return !strcmp(page_runtime::Said(english).text, expected);
}

static void phrases() {
    assert(says("Boost", "Boost") && says("3 faults", "3 faults"));
    install("pl\nCharge\tNa\xC5\x82" "adowanie\n# faults\tb\xC5\x82\xC4\x99" "dy: #\n"
            "# of #\t# z #\nMap 1\tMapa 1\n\xBC mile\t\xC2\xBC mili\n");
    assert(says("Charge", "Na\xC5\x82" "adowanie") && says("charge", "charge") && says("Charg", "Charg"));
    assert(says("13 faults", "b\xC5\x82\xC4\x99" "dy: 13") && says("2 of 14", "2 z 14"));
    assert(says("Map 1", "Mapa 1") && says("Map 2", "Map 2") && says("12.5", "12.5") && says("", ""));
    assert(says("\xBC mile", "\xC2\xBC mili") && says("\xB0" "C", "\xB0" "C"));
    char cut[6];
    assert(page_runtime::words().say("Charge", cut, sizeof cut) && !strcmp(cut, "Na\xC5\x82" "a"));
}

static void damaged() {
    const char* const files[] = {"", "pl", "pl\nCharge", "pl\nCharge\n", "pl\nCharge\tA\tB\n", "pl\tx\nCharge\tA\n",
        "pl\nCharge\t\n", "pl\n\tA\nCharge\tA\n", "pl\nCharge\tA\n# faults\tfaults\n", "pl\nCharge\tA\nOil\t\xC5\n",
        "pl\nCharge\tA\nOil\tO\xF0\x9F\x98\x80\n", "pl\nCharge\tA\nOil\t\xED\xA0\x80\n"};
    for (unsigned i = 0; i < sizeof files / sizeof files[0]; ++i) {
        install(files[i]);
        assert(says("Charge", "Charge"));
    }
    char long_phrase[260] = "pl\nCharge\tA\nMap #\t";
    memset(long_phrase + strlen(long_phrase), ' ', 210);
    strcat(long_phrase, "#\n");
    install(long_phrase);
    assert(says("Charge", "Charge"));
    install("pl\nCharge\tA\0B\n", 14);
    assert(says("Charge", "Charge"));
    static char large[40000];
    memset(large, 'a', sizeof large);
    memcpy(large, "pl\nCharge\t", 10);
    large[sizeof large - 1] = '\n';
    install(large, sizeof large);
    assert(says("Charge", "Charge"));
    assert(!unlink("language"));
    page_runtime::words().load(".");
    assert(says("Charge", "Charge"));
}

static void letters() {
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    bmw::PluginApp page(dispatcher, bmw::BasicString<char>("Test"), bundle, bundle);
    install("ja\nCharge\t\xE5\x85\x85\xD0\x96 A\nOil\tOel\n");
    assert(page_runtime::show(page, 1, "Charge") && !*bmw::narrow);
    const unsigned short expected[] = {0x5145, 0x0416, ' ', 'A', 0};
    assert(!memcmp(bmw::wide, expected, sizeof expected));
    assert(page_runtime::show(page, 1, "Oil") && !strcmp(bmw::narrow, "Oel"));
    // iDrive takes these signs of an untranslated text as they are
    assert(page_runtime::show(page, 1, "\xB0" "F") && !strcmp(bmw::narrow, "\xB0" "F"));
    const page_runtime::Wide<8> cut("a\xE5\x85");
    assert(cut.text[0] == 'a' && !cut.text[1]);
    const page_runtime::Wide<3> small("abcdef");
    assert(small.text[1] == 'b' && !small.text[2]);
    assert(!unlink("language"));
}

int main() {
    phrases();
    damaged();
    letters();
    puts("words passed");
    return 0;
}
