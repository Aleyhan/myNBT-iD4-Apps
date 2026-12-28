// SPDX-License-Identifier: GPL-3.0-only
// choices for the whole head unit: our pages look for these files when they start
const { InstallError } = require('./errors');
const { HMI } = require('./phone/paths');
const { put } = require('./put');

const OPTIONS = {
  'while-driving': { name: 'Apps while driving', file: HMI + '/nbt-apps-while-driving' },
  'come-back': { name: 'Reopen last page', file: HMI + '/nbt-apps-come-back' },
};
const NOTHING = Buffer.alloc(0);

function optionOf(id) {
  if (!Object.hasOwn(OPTIONS, id)) throw new InstallError('Unknown option.');
  return OPTIONS[id];
}

async function test(session, kind, path) {
  const { code } = await session.execute(`test ${kind} '${path}'`, { stdin: NOTHING, timeout: 30, check: false });
  if (code !== 0 && code !== 1) throw new InstallError('Cannot check ' + path);
  return code === 0;
}

async function readOption(session, id) {
  const { file } = optionOf(id);
  const there = await test(session, '-e', file);
  if (await test(session, '-L', file) || there && !await test(session, '-f', file)) {
    throw new InstallError('Expected a regular file: ' + file);
  }
  return there;
}

async function setOption(session, id, on) {
  const { name, file } = optionOf(id);
  if (typeof on !== 'boolean') throw new InstallError(`Unknown choice for ${name}.`);
  await readOption(session, id);
  const run = (command, { stdin = NOTHING, check = true } = {}) => session.execute(command, { stdin, timeout: 30, check });
  await run(`rm -f '${file}.tmp'`);
  if (on) await put(run, Buffer.from('1\n'), file, '0644');
  else await run(`rm -f '${file}'`);
  if (await readOption(session, id) !== on) throw new InstallError('The choice did not reach the head unit.');
  return on;
}

module.exports = { OPTIONS, readOption, setOption };
