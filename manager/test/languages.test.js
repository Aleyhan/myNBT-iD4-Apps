// SPDX-License-Identifier: GPL-3.0-only
// which language the window proposes for an app
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

const CODE = fs.readFileSync(join(__dirname, '../src/renderer/languages.js'), 'utf8');
const LIST = [{ id: 'en', name: 'English' }, { id: 'pl', name: 'Polski' }];

function open(stored = {}) {
  const fields = { languages: {}, language: { replaceChildren() {} }, 'language-state': {} };
  const window = {};
  vm.runInNewContext(CODE, { window, Option: class {}, document: { getElementById: id => fields[id] },
    localStorage: { getItem: key => stored[key] ?? null, setItem: (key, value) => { stored[key] = value; } } });
  window.languages.fill(LIST);
  const choose = (app, state, id) => {
    window.languages.show(app, state, { busy: false, choose() {} });
    fields.language.value = id;
    fields.language.onchange();
  };
  return { ...window.languages, choose, note: () => fields['language-state'].textContent };
}

const FAULTS = { id: 'fault-codes' }, BATTERY = { id: 'battery' };
const polish = { installed: true, language: 'pl' };

test('the last choice counts for every app, also after a restart of the Manager', () => {
  const stored = {};
  const { choose, chosen } = open(stored);
  choose(FAULTS, undefined, 'pl');
  assert.equal(chosen(BATTERY), 'pl');
  choose(BATTERY, undefined, 'en');
  assert.equal(chosen(FAULTS), 'en');
  assert.equal(chosen(FAULTS, polish), 'en');
  assert.equal(open(stored).chosen(FAULTS), 'en');
});

test('without a choice an installed app keeps its language and a new one is English', () => {
  const { chosen, differs } = open();
  assert.equal(chosen(FAULTS, polish), 'pl');
  assert.equal(differs(FAULTS, polish), false);
  assert.equal(chosen(FAULTS), 'en');
  assert.equal(open({ language: 'xx' }).chosen(FAULTS), 'en');
});

test('a repair after an error keeps the language the app was to get', () => {
  const { chosen, differs } = open();
  const failed = { error: 'Read-back mismatch', language: 'pl' };
  assert.equal(chosen(FAULTS, failed), 'pl');
  assert.equal(differs(FAULTS, failed), false);
});

test('an installed app in another language offers the change and says what is there', () => {
  const { choose, differs, note, show } = open();
  choose(BATTERY, undefined, 'en');
  show(FAULTS, polish, { busy: false, choose() {} });
  assert.equal(differs(FAULTS, polish), true);
  assert.equal(note(), 'On the NBT: Polski');
});

test('Android Auto and CarPlay have no language to choose', () => {
  const { chosen, differs } = open({ language: 'pl' });
  const phone = { id: 'android-auto-and-carplay', releases: true };
  assert.equal(chosen(phone), 'en');
  assert.equal(differs(phone, { installed: true }), false);
});
