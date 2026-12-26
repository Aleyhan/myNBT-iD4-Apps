// SPDX-License-Identifier: GPL-3.0-only
// DID profiles of detected control units and the Boost and torque values taken from them
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { choices, profilesFor, suggestions, PROFILES } = require('#nbt/profiles');
const { sportChannels } = require('#nbt/sport-channels');
const { fromProfile } = require('#boost/dids');

const unit = (table, ecu = '12') => ({ status: 'known', ecu, table, name: table });

test('the generated MEVD17.2 profile matches the Boost and torque defaults', () => {
  assert.deepEqual(fromProfile(profilesFor([unit('MEVD172')])).settings,
    { ecu: '12', live: '4205', liveScale: '0.078125', ambient: '4201', ambientScale: '0.0390625' });
  assert.equal(fromProfile(profilesFor([unit('D72N47A0')])).settings.live, '4841');
  // the pressure before the throttle, not the manifold signal at 4205
  assert.deepEqual(fromProfile(profilesFor([unit('MSD87')])).settings,
    { ecu: '12', live: '4A2C', liveScale: '0.0390625', ambient: '4201', ambientScale: '0.0829175' });
  assert.equal(fromProfile(profilesFor([unit('MSV90')])), null);
});

test('known tables at their own address give a profile, one without DIDs no values', () => {
  assert.deepEqual(profilesFor([{ status: 'unknown', ecu: '12', unit: 'DME', index: '0F0000' }])['12'].values, {});
  assert.deepEqual(profilesFor([{ status: 'unknown', ecu: '12', index: 'bad' }]), {});
  assert.deepEqual(profilesFor([unit('NOPE')])['12'].values, {});
  assert.deepEqual(profilesFor([unit('MEVD172', '18')]), {});
  assert.deepEqual(profilesFor([unit('toString')])['12'].values, {});
  assert.ok(profilesFor([unit('GSB231', '18')])['18'].values.gearbox_oil);
  assert.equal(profilesFor([unit('GKEHY23', '18')])['18'].values.gearbox_oil.did, 'DA12');
  // the double-clutch gearbox gives its oil sump only inside its long reply of live values
  const { did, at, bytes, signed, add } = PROFILES.DKG_10.values.gearbox_oil;
  assert.deepEqual([did, at, bytes, signed, add], ['DE30', 24, 2, true, 0]);
});

test('a pressure the reader cannot scale is not offered', () => {
  const values = structuredClone(PROFILES.MEVD172.values);
  const engine = { 12: { table: 'X', name: 'X', values } };
  values.boost_abs.signed = true;
  assert.equal(fromProfile(engine), null);
  values.boost_abs.signed = false;
  values.ambient.add = -1;
  assert.equal(fromProfile(engine), null);
  assert.equal(fromProfile({}), null);
  const apps = new Map([['boost-and-torque', { fromProfile }], ['other', {}]]);
  assert.deepEqual(Object.keys(suggestions(apps, profilesFor([unit('MEVD172')]))), ['boost-and-torque']);
});

test('the tables to choose by hand are the engine tables that give both pressures', () => {
  const list = choices({ fromProfile });
  assert.ok(list.some(({ table, name }) => table === 'MEVD172' && name === 'MEVD17.2'));
  assert.ok(list.every(({ settings }) => settings.ecu === '12'));
  assert.ok(!list.some(({ table }) => table === 'GSB231'));
  assert.equal(choices({}), undefined);
});

test('an engine that answers with an index no table names turns the Sport values off', () => {
  const { fallbackChannels } = require('#nbt/sport-channels');
  const engine = profilesFor([{ status: 'unknown', ecu: '12', unit: 'DME', index: '0F0000' }]);
  assert.deepEqual(fallbackChannels().fromProfile(engine).settings, { 12: '' });
  assert.equal(fromProfile(engine), null);
});

test('every control unit detection can name has its values or a written reason', () => {
  const { tables, absent, chosen, filter, indirect, unlisted } = require('../../platform/ecu-profiles/tables.json');
  const { values } = require('../../platform/ecu-profiles/values.json');
  const { variants } = require('../../platform/ecu-identify/variants.json');
  assert.deepEqual(Object.keys(PROFILES).sort(), Object.keys(tables).sort());
  for (const { ecu, table } of variants) {
    if (ecu !== '12' && ecu !== '18') continue;
    assert.ok(tables[table] === ecu ? !unlisted[table] : unlisted[table], table);
  }
  for (const [table, ecu] of Object.entries(tables)) {
    for (const [name, value] of Object.entries(values)) {
      if (value.ecu !== ecu || value.optional) continue;
      if (value.needs === 'filter' && !filter.includes(table)) {
        assert.equal(PROFILES[table].values[name], undefined, table + ' ' + name);
        continue;
      }
      assert.equal(Boolean(PROFILES[table].values[name]), !absent[table]?.[name], table + ' ' + name);
    }
  }
  for (const table of [...Object.keys(absent), ...Object.keys(chosen), ...filter, ...indirect]) assert.ok(tables[table], table);
});

test('the battery sensor is read as one reply, or value by value through the temporary list', () => {
  const names = ['battery_voltage', 'battery_current', 'battery_temp'];
  const { prepare } = sportChannels(names, { '12': '' });
  for (const [table, { ecu, direct, values }] of Object.entries(PROFILES)) {
    if (ecu !== '12') continue;
    const lines = prepare({ '12': table }).toString();
    if (direct === false) assert.equal(lines, '12 428D 2 0.00025 1 6 0 list\n12 4286 2 0.08 1 -200 0 list\n' +
      `12 428C 2 ${values.battery_temp.mul} 1 -50 0 list\n`, table);
    else assert.equal(lines, '12 402B 2 0.00025 1 6 0 @2\n12 402B 2 0.08 1 -200 0 @4\n12 402B 2 0.1 1 0 1 @0\n', table);
  }
});

test('a detected unit without values gets a note', () => {
  const health = require('../../apps/tuning-health/installer/channels');
  const { detectTable } = require('#boost/dids');
  const note = (from, ...units) => from(profilesFor(units)).note;
  for (const from of [health.fromProfile, detectTable]) {
    assert.equal(note(from, unit('MEVD172Y')), undefined);
    assert.match(note(from, unit('MSS08')), /^This version has no values for MSS08/);
    assert.equal(note(from, unit('D75BX7A0')), undefined);
  }
  assert.match(note(detectTable, unit('MSV90')), /no values/);
});
