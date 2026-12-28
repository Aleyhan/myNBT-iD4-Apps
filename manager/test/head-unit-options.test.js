// SPDX-License-Identifier: GPL-3.0-only
// the options for all pages: one file each on the head unit, off until someone turns it on
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join, resolve } = require('node:path');
const { test } = require('node:test');

const handlers = new Map();
require.cache[require.resolve('electron')] = { loaded: true, exports: { ipcMain: { handle: (name, fn) => handlers.set(name, fn) } } };
const { consentStore } = require('#main/consent');
const { registerHandlers } = require('#main/ipc');
const { OPTIONS, readOption, setOption } = require('#nbt/head-unit-options');
const { connect: connectDemo } = require('#tools/demo/head-unit');
const { FakeHeadUnit } = require('#tools/fake-head-unit');

const LOCKED = 'Another Manager holds the lock.';
const DRIVING = 'while-driving';
const FILE = OPTIONS[DRIVING].file;

async function headUnit(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'head-unit-options-'));
  t.after(() => fs.rm(root, { recursive: true, force: true }));
  const unit = new FakeHeadUnit(join(root, 'nbt'));
  await unit.seed();
  return { root, unit, file: unit.path(FILE) };
}

const exists = path => fs.access(path).then(() => true, () => false);

test('off without a file, saved as a whole file and gone again when turned off', async t => {
  const { unit, file } = await headUnit(t);
  assert.equal(await readOption(unit, DRIVING), false);
  assert.equal(await setOption(unit, DRIVING, true), true);
  assert.equal(await readOption(unit, DRIVING), true);
  assert.equal(await fs.readFile(file, 'utf8'), '1\n');
  assert.equal(await setOption(unit, DRIVING, true), true);
  assert.equal(await setOption(unit, DRIVING, false), false);
  assert.deepEqual([await exists(file), await exists(file + '.tmp')], [false, false]);
  assert.equal(await setOption(unit, DRIVING, false), false);
  for (const command of unit.sent) assert.ok(command.includes(FILE), command);
});

test('what an interrupted save left does not count and goes with the next one', async t => {
  const { unit, file } = await headUnit(t);
  await fs.writeFile(file + '.tmp', '1');
  assert.equal(await readOption(unit, DRIVING), false);
  await setOption(unit, DRIVING, false);
  assert.equal(await exists(file + '.tmp'), false);
});

test('a copy that differs, a folder in its place and an unknown choice change nothing', async t => {
  const { unit, file } = await headUnit(t);
  unit.corrupt = 'nbt-apps-while-driving';
  await assert.rejects(setOption(unit, DRIVING, true), /Read-back mismatch/);
  assert.deepEqual([await exists(file), await exists(file + '.tmp')], [false, false]);
  unit.sent.length = 0;
  await assert.rejects(setOption(unit, DRIVING, 'yes'), /Unknown choice/);
  assert.deepEqual(unit.sent, []);
  await fs.mkdir(file);
  await assert.rejects(readOption(unit, DRIVING), /Expected a regular file/);
  await assert.rejects(setOption(unit, DRIVING, true), /Expected a regular file/);
});

test('the two options do not touch each other and an unknown one is refused', async t => {
  const { unit } = await headUnit(t);
  assert.equal(await setOption(unit, 'come-back', true), true);
  assert.deepEqual([await readOption(unit, 'come-back'), await readOption(unit, DRIVING)], [true, false]);
  assert.equal(await fs.readFile(unit.path('/var/opt/hmi/data/rw/nbt-apps-come-back'), 'utf8'), '1\n');
  assert.equal(await setOption(unit, DRIVING, true), true);
  assert.equal(await setOption(unit, 'come-back', false), false);
  assert.equal(await readOption(unit, DRIVING), true);
  unit.sent.length = 0;
  for (const id of ['other', 'toString', undefined]) await assert.rejects(readOption(unit, id), /Unknown option/);
  assert.deepEqual(unit.sent, []);
});

async function setup(t, { consent = true } = {}) {
  const { root, unit } = await headUnit(t);
  if (consent) await consentStore(root).accept();
  const lines = [];
  const held = { by: null };
  registerHandlers({ root: resolve(__dirname, '../..'), payload: 'payload', userData: root, apps: new Map(), downloads: {},
    adapters: () => [], journal: { write: line => lines.push(line), failure() {}, watch: session => session },
    connectHeadUnit: async (...args) => {
      const demo = await connectDemo(...args);  // answers the checks of a login
      return { ...demo, close() {}, execute: (command, how) => (command.includes('/nbt-apps-') ? unit : demo).execute(command, how) };
    },
    lock: async (_session, action) => {
      if (held.by) throw new Error(LOCKED);
      return action();
    } });
  const frame = {};
  const call = (name, args) => handlers.get('installer:' + name)(
    { senderFrame: frame, sender: { mainFrame: frame, send() {}, isDestroyed: () => false } }, args);
  const connect = async () => assert.deepEqual(
    await call('connect', { host: '169.254.199.99', port: 22, user: 'root', password: 'test-password' }), { value: {} });
  return { unit, lines, held, call, connect };
}

test('the window reads the choice without the lock and saves it under the lock', async t => {
  const { lines, held, call, connect } = await setup(t);
  assert.match((await call('option', { id: DRIVING })).error, /Connect to the head unit first/);
  await connect();
  held.by = 'someone';
  assert.deepEqual(await call('option', { id: DRIVING }), { value: false });
  assert.deepEqual(await call('option', { id: DRIVING, on: true }), { error: LOCKED });
  held.by = null;
  assert.deepEqual(await call('option', { id: DRIVING, on: true }), { value: true });
  assert.deepEqual(await call('option', { id: DRIVING }), { value: true });
  assert.ok(lines.includes('Apps while driving: on. Restart the NBT to apply it.'));
  assert.deepEqual(await call('option', { id: DRIVING, on: false }), { value: false });
  await call('option', { id: 'come-back', on: false });
  assert.ok(lines.includes('Reopen last page: off. Restart the NBT to apply it.'));
  assert.match((await call('option', { id: DRIVING, on: 1 })).error, /Unknown choice/);
});

test('without the disclaimer it can be read but not changed', async t => {
  const { unit, call, connect } = await setup(t, { consent: false });
  await connect();
  assert.deepEqual(await call('option', { id: DRIVING }), { value: false });
  unit.sent.length = 0;
  assert.match((await call('option', { id: DRIVING, on: true })).error, /Accept the disclaimer first/);
  assert.deepEqual(unit.sent, []);
});
