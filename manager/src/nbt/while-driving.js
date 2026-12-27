// SPDX-License-Identifier: GPL-3.0-only
// one choice for the whole head unit: our pages look for this file when they start
const { InstallError } = require('./errors');
const { HMI } = require('./phone/paths');
const { put } = require('./put');

const FILE = HMI + '/nbt-apps-while-driving';
const NOTHING = Buffer.alloc(0);

async function test(session, kind, path) {
  const { code } = await session.execute(`test ${kind} '${path}'`, { stdin: NOTHING, timeout: 30, check: false });
  if (code !== 0 && code !== 1) throw new InstallError('Cannot check ' + path);
  return code === 0;
}

async function readWhileDriving(session) {
  const there = await test(session, '-e', FILE);
  if (await test(session, '-L', FILE) || there && !await test(session, '-f', FILE)) {
    throw new InstallError('Expected a regular file: ' + FILE);
  }
  return there;
}

async function setWhileDriving(session, on) {
  if (typeof on !== 'boolean') throw new InstallError('Unknown choice for the apps while driving.');
  await readWhileDriving(session);
  const run = (command, { stdin = NOTHING, check = true } = {}) => session.execute(command, { stdin, timeout: 30, check });
  await run(`rm -f '${FILE}.tmp'`);
  if (on) await put(run, Buffer.from('1\n'), FILE, '0644');
  else await run(`rm -f '${FILE}'`);
  if (await readWhileDriving(session) !== on) throw new InstallError('The choice did not reach the head unit.');
  return on;
}

module.exports = { FILE, readWhileDriving, setWhileDriving };
