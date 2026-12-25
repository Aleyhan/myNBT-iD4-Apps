// SPDX-License-Identifier: GPL-3.0-only
// HMI delegates and reader records for the offline page flow
#ifndef APPS_FAULT_CODES_PAGE_TEST_PAGE_FRAMEWORK_HPP
#define APPS_FAULT_CODES_PAGE_TEST_PAGE_FRAMEWORK_HPP
// no other app shares the notice in the fixture
#define RAM3_APPS_NOTICE "missing/notice"
#define FAULTS_LIBRARY "fault-library.test"
// first, as the texts in it are made its own way
#include "apps/fault-codes/page/test_page_table.hpp"
#include "apps/fault-codes/page/page.hpp"
#include "apps/fault-codes/page/test_page_clock.hpp"
#include <map>
#include <string>

namespace fixture {
static unsigned reads, clears, polls, revokes, abandoned, operation, unit;
static faults::Kind kind;
static const char* result_text;
static const char* progress_text;
static faults::ReaderEvent next_event;
}

namespace bmw {
class IDispatcher {};
class Bundle {};
static std::map<unsigned, FocusHandler> states, actions;
static std::map<unsigned, std::string> models;
static std::map<unsigned, bool> visibility;
static std::map<unsigned, unsigned> images;
static CdsDelegate cds[2];

PluginApp::PluginApp(IDispatcher&, BasicString<char>, const Bundle&, const Bundle&) {}
PluginApp::~PluginApp() {}
void PluginApp::post(Runnable* task, unsigned delay_ms) {
    pthread_mutex_lock(&fixture::posts_lock);
    const fixture::Post post = {task, fixture::wall_ms + delay_ms};
    fixture::posts.push_back(post);
    pthread_mutex_unlock(&fixture::posts_lock);
}

void PluginApp::addHandler(unsigned state, unsigned event, const FocusHandler& handler) {
    assert(event == 1 && handler.object);
    states[state] = handler;
}

void PluginApp::addHandler(unsigned action, const FocusHandler& handler) {
    assert(handler.object);
    actions[action] = handler;
}

void PluginApp::triggerEvent(unsigned) {}
void PluginApp::triggerEvent(unsigned, const Parcel&) {}

bool PluginApp::updateModel(unsigned model, const char* text) {
    duringModel();
    models[model] = text;
    return true;
}

bool PluginApp::updateModel(unsigned, const BasicString<unsigned short>&) { return assert(!"no language"), false; }
ImageID::ImageID(unsigned id) : words_() { words_[0] = id; }
bool PluginApp::updateModel(unsigned model, const ImageID& image) {
    duringModel();
    memcpy(&images[model], &image, sizeof(unsigned));
    return true;
}

void PluginApp::setProperty(unsigned component, unsigned property, const Parcel& data) {
    if (property == 3) data.readBool(visibility[component]);
}

void PluginApp::cdsAddPropertyChangedEventHandler(BasicString<char>& property, unsigned, const CdsDelegate& route) {
    cds[strcmp(property.data(), "engine.RPMSpeed") != 0] = route;
}

static unsigned cds_gets;
void PluginApp::cdsGetPropertyAsync(BasicString<char>&, const CdsDelegate&) { ++cds_gets; }
static unsigned stopped;
static void send(unsigned id, const char* text);
void PluginApp::cdsRemovePropertyChangedEventHandler(BasicString<char>&) { assert(false); }
void PluginApp::stop() {
    ++stopped;
    assert(cds[0].object && cds[1].object);
    send(0, "{\"RPMSpeed\":700}");
    const unsigned reads = fixture::reads;
    const FocusHandler& action = actions[faults::read_action];
    assert(action.function(action.object, Parcel(true)));
    assert(fixture::reads == reads);
}

static void focus(unsigned state, bool active = true) {
    assert(states.count(state));
    const FocusHandler& route = states[state];
    assert(route.function(route.object, Parcel(active)));
}

static void press(unsigned id, int row = -1) {
    pressed_row = row;
    assert(actions.count(id));
    const FocusHandler& route = actions[id];
    assert(route.function(route.object, Parcel(true)));
}

static void send(unsigned id, const char* text) {
    unsigned short payload[160];
    assert(strlen(text) < sizeof payload / sizeof *payload);
    unsigned i = 0;
    do payload[i] = static_cast<unsigned char>(text[i]); while (text[i++]);
    const CdsDelegate& route = cds[id];
    assert(route.function(route.object, BasicString<unsigned short>(payload)));
}
}

#include "apps/fault-codes/page/test_page_reader.hpp"
#endif
