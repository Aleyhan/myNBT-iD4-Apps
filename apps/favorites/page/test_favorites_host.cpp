// SPDX-License-Identifier: GPL-3.0-only
// host unit tests for Favorites thresholds, Cold Start, debounce, RDC, gear/body and i18n
#include "apps/favorites/page/screen.hpp"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace favorites;
using sport_page::Favorites;

static void testColdStartAndGear() {
    Favorites app;
    unsigned ids[img_count];
    // BMW CDS numeric gear: 0 invalid, 1=N, 2=R, 3=P, 4=D
    app.deliver(feed_gear, "{\"gear\":2}", 900);
    assert(!strcmp(app.state().gear, "R"));
    app.deliver(feed_gear, "{\"gear\":3}", 1000);
    assert(!strcmp(app.state().gear, "P"));
    // ICE RISK <=3.0 C must not hide COLD START WAIT/GO on cold mornings
    app.deliver(feed_ext, "{\"temperatureExterior\":1.5}", 1000);
    SportData d = {990, 0, 0, 46, 42, SPORT_RPM | SPORT_KMH | SPORT_COOLANT | SPORT_OIL};
    // entry at 990 RPM stays latched WAIT (must prove 2s below 980)
    app.expire(1000);
    app.select(d, ids);
    assert(app.state().enginePhase() == eng_wait);
    assert(strstr(app.text(tx_chk_title), "COLD START") != 0);
    d.rpm = 780;
    app.expire(3000);
    app.select(d, ids);
    assert(app.state().enginePhase() == eng_wait);
    app.expire(4999);
    app.select(d, ids);
    assert(app.state().enginePhase() == eng_wait);
    app.expire(5000);
    app.select(d, ids);
    assert(app.state().enginePhase() == eng_go);
    assert(strstr(app.text(tx_chk_title), "GO 780") != 0);
    // stopped in D must NOT say GO; moving clears latch
    app.deliver(feed_gear, "{\"gear\":4}", 5500);
    app.expire(5600);
    app.select(d, ids);
    assert(app.state().enginePhase() == eng_warming);
    // valid RPM with missing oil/coolant must NOT show eng_off; once ICE RISK expires, shows LIMITED DATA
    app.expire(8000);
    SportData no_temp = {1800, 50, 0, 0, 0, SPORT_RPM | SPORT_KMH};
    app.select(no_temp, ids);
    assert(app.state().enginePhase() == eng_warming);
    assert(strstr(app.text(tx_chk_title), "LIMITED DATA") != 0);
}

static void testThermalHealthDebounceAndUnits() {
    Favorites app;
    unsigned ids[img_count];
    SportData d = {2000, 90, 0, 117, 129, SPORT_RPM | SPORT_KMH | SPORT_COOLANT | SPORT_OIL};
    app.expire(10000);
    app.select(d, ids);
    assert(app.state().enginePhase() == eng_high);
    assert(strstr(app.text(tx_chk_title), "COOLANT 117") != 0);
    d.coolant = 108;
    d.oil = 143;
    app.select(d, ids);
    assert(app.state().enginePhase() == eng_hot);
    // rail >600ms apart stays unpaired (lvl_none), single transient spike <2s debounced
    d.oil = 105;
    app.didReply(ch_rail_act, 23200, 10000);
    app.didReply(ch_rail_tgt, 28400, 10601);
    app.expire(10650);
    app.select(d, ids);
    assert(!app.state().railRaw().paired && app.state().rail().level == lvl_none);
    app.didReply(ch_rail_tgt, 28400, 10500);
    app.expire(10660);
    app.select(d, ids);
    assert(app.state().rail().level == lvl_ok);
    app.didReply(ch_rail_act, 23200, 12700);
    app.didReply(ch_rail_tgt, 28400, 12700);
    app.expire(12700);
    app.select(d, ids);
    assert(app.state().rail().level == lvl_crit && !strcmp(app.text(tx_rail_tag), "LOW"));
    // lambda warn shows DIFF, crit shows LEAN
    app.didReply(ch_lam_act, 4383, 13000);
    app.didReply(ch_lam_tgt, 4096, 13000);
    app.expire(13000);
    app.didReply(ch_lam_act, 4383, 15100);
    app.didReply(ch_lam_tgt, 4096, 15100);
    app.expire(15100);
    app.select(d, ids);
    assert(app.state().lambda().level == lvl_warn && !strcmp(app.text(tx_lam_tag), "DIFF"));
    // unit conversion for mpg US (unit 3) and mph (unit 2)
    app.deliver(feed_avg_cons, "{\"averageConsumption\":{\"averageConsumption2\":30.0,\"unit\":3}}", 15100);
    app.deliver(feed_avg_spd, "{\"averageSpeed\":{\"averageSpeed2\":62.1,\"unit\":2}}", 15100);
    app.select(d, ids);
    assert(!strcmp(app.text(tx_avg), "7.8") && !strcmp(app.text(tx_avg_spd), "100 km/h"));
}

static void testRdcDoorsBatteryAndI18n() {
    Favorites app;
    unsigned ids[img_count];
    SportData d = {900, 0, 0, 90, 95, SPORT_RPM | SPORT_KMH | SPORT_COOLANT | SPORT_OIL};
    // with 0 wheels reporting, RDC must show "--" and "No RDC data", never OK
    app.expire(10000);
    app.select(d, ids);
    assert(!strcmp(app.text(tx_rdc_tag), "--") && strstr(app.text(tx_rdc_foot), "No RDC") != 0);
    Channels ch;
    ch.loaded = true;
    for (unsigned i = 0; i < ch_count; ++i) {
        ch.scales[i].present = true;
        ch.scales[i].bytes = i == ch_charge_air ? 1 : 2;
        ch.scales[i].ecu = i >= ch_rdc_fl ? 0x29 : (i == ch_gearbox ? 0x18 : 0x12);
        ch.scales[i].did = 0x1000 + i;
    }
    app.useChannels(ch);
    // battery 255 rejected; doors/lid value 2 (invalid/not fitted) rejected
    app.deliver(feed_bat, "{\"battery\":255}", 10000);
    assert(!app.state().bat.stamp);
    app.deliver(feed_lid, "{\"lid\":2}", 10000);
    assert(!app.state().body.hood);
    // hot-only wheel must label HOT, not LOW
    app.didReply(ch_rdc_fl, (88u << 8) | 68u, 10000);
    app.didReply(ch_rdc_fr, (88u << 8) | 140u, 10000);
    app.didReply(ch_rdc_rl, (104u << 8) | 68u, 10000);
    app.didReply(ch_rdc_rr, (104u << 8) | 68u, 10000);
    app.select(d, ids);
    assert(!strcmp(app.text(tx_rdc_tag), "HOT") && strstr(app.text(tx_rdc_foot), "100 C") != 0);
    // moving: coolant overheat outranks open door; parked: open door outranks coolant
    app.didReply(ch_rdc_fr, (88u << 8) | 68u, 10050);
    app.deliver(feed_lid, "{\"lid\":1}", 10050);
    d.coolant = 126;
    d.kmh = 80;
    app.select(d, ids);
    assert(strstr(app.text(tx_chk_title), "COOLANT") != 0);
    d.kmh = 0;
    app.deliver(feed_lang, "{\"language\":16}", 10100);
    app.select(d, ids);
    assert(ids[im_bg_full] == 55001u && strstr(app.text(tx_chk_title), "KAPUT ACIK") != 0);
    // door state persists >8s without expiring; partial door update preserves omitted open doors
    app.deliver(feed_doors, "{\"doors\":{\"driver\":1,\"passenger\":0}}", 10200);
    app.deliver(feed_doors, "{\"doors\":{\"passenger\":1}}", 10300);
    assert(app.state().body.fl && app.state().body.fr);
    app.expire(25000);
    assert(app.state().body.hood && app.state().body.fl);
}

int main() {
    testColdStartAndGear();
    testThermalHealthDebounceAndUnits();
    testRdcDoorsBatteryAndI18n();
    puts("favorites host tests ok");
    return 0;
}
