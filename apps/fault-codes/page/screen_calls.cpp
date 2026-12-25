// SPDX-License-Identifier: GPL-3.0-only
// iDrive model and property calls made without the page lock, one drawing thread at a time
#include "apps/fault-codes/page/page.hpp"
#include "platform/idrive/data_table.hpp"
#include <string.h>

namespace faults {
namespace {
template<class Value> bool give(bmw::PluginApp& page, unsigned id, const Value& value) {
    return page.updateModel(id, value);
}
// the page has put its words into its language already
bool give(bmw::PluginApp& page, unsigned id, const char* text) { return page_runtime::showSaid(page, id, text); }
}

// iDrive may wait inside a call for the blur of a split change, whose handler takes the page lock, so the lock is
// let go around every call; a call that outlived its visit or the page commits nothing
template<class Value> bool Page::send(unsigned id, const Value& value, bool& ok) {
    const unsigned visit = visit_;
    pthread_mutex_unlock(&lock_);
    ok = give(*this, id, value);
    pthread_mutex_lock(&lock_);
    return visit == visit_ && !closing_;
}
template bool Page::send(unsigned, const bmw::DataTableBase&, bool&);
template bool Page::send(unsigned, const bmw::ImageID&, bool&);

bool Page::property(unsigned id, unsigned key, const bmw::Parcel& value) {
    const unsigned visit = visit_;
    pthread_mutex_unlock(&lock_);
    setProperty(id, key, value);
    pthread_mutex_lock(&lock_);
    return visit == visit_ && !closing_;
}

// false when the visit ended during the call
bool Page::row(unsigned state, unsigned index, const char* text, bool hide_empty) {
    if (drawn_[index] && !strcmp(texts_[index], text)) return true;
    bool ok = false;
    if (!send(model(state, index), text, ok)) return false;
    drawn_[index] = ok;
    if (ok) snprintf(texts_[index], sizeof texts_[index], "%s", text);
    return !hide_empty || reveal(state, index, *text != 0);
}

bool Page::reveal(unsigned state, unsigned index, bool visible) {
    static bmw::Parcel show(true), hide(false);
    return property(component(state, index), 3, visible ? show : hide) &&
           property(component(state, index), 1, visible ? show : hide);
}

// a button has a fixed text, so only its state is kept
bool Page::button(unsigned state, unsigned index, bool visible) {
    if (drawn_[index] && (*texts_[index] != 0) == visible) return true;
    if (!reveal(state, index, visible)) return false;
    drawn_[index] = true;
    strcpy(texts_[index], visible ? "shown" : "");
    return true;
}

void Page::forgetLists() {
    listed_ = false;
    ++lists_;
}

bool Page::drawList(unsigned state, const bmw::DataTableBase& rows) {
    const unsigned lists = lists_;
    bool ok = false;
    if (!send(model(state, list_row), rows, ok)) return false;
    listed_ = ok && lists == lists_;
    return true;
}

// a second caller only asks for another pass, which the drawing thread makes for the screen focused by then
void Page::draw() {
    if (drawing_) {
        again_ = true;
        return;
    }
    drawing_ = true;
    do {
        again_ = false;
        if (focused_ == home) drawHome(focused_);
        else if (focused_ == unit_screen) drawUnit(focused_);
        else if (focused_ == confirm_screen) drawConfirm(focused_);
        else if (focused_ == detail) drawDetail(focused_);
        else if (focused_ == result_screen) drawResult(focused_);
    } while (again_ && !closing_);
    drawing_ = false;
}
}
