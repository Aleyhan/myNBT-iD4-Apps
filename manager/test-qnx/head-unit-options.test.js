// SPDX-License-Identifier: GPL-3.0-only
// the options for all pages, against real QNX commands
const assert = require('node:assert/strict');
const { after, before, test } = require('node:test');
const { OPTIONS } = require('#nbt/head-unit-options');
const { openManager } = require('../tools/qnx/window');

const ID = 'come-back';
const FILE = OPTIONS[ID].file;
let manager;
before(async () => {
  manager = await openManager('head-unit-options');
  await manager.shell("mkdir -p '/var/opt/hmi/data/rw'");
  await manager.connect();
});
after(() => manager?.stop());

const saved = () => manager.call('option', { id: ID });
const save = on => manager.call('option', { id: ID, on });

test('turned on, kept over a restart and turned off', async () => {
  assert.equal(await saved(), false);
  assert.equal(await save(true), true);
  assert.equal(await manager.shell(`cat '${FILE}'`), '1\n');
  assert.match(await manager.shell(`ls -l '${FILE}'`), /^-rw-r--r--/);
  await manager.restart();
  await manager.connect();
  assert.equal(await saved(), true);
  assert.equal(await save(false), false);
  assert.equal(await saved(), false);
});

test('a save that lost its connection leaves the choice as it was', async () => {
  manager.hooks.before = command => { if (command.startsWith('chmod')) manager.drop(); };
  await assert.rejects(save(true));
  manager.hooks.before = undefined;
  await manager.restart();
  await manager.connect();
  assert.equal(await saved(), false);
  assert.equal(await save(true), true);
  assert.equal(await save(false), false);
  assert.equal(await manager.shell(`test -e '${FILE}.tmp' && echo left || echo clean`), 'clean\n');
});

test('a link in its place is refused', async () => {
  await manager.shell(`ln -s /dev/null '${FILE}'`);
  await assert.rejects(saved(), /Expected a regular file/);
  await assert.rejects(save(true), /Expected a regular file/);
  await manager.shell(`rm -f '${FILE}'`);
});
