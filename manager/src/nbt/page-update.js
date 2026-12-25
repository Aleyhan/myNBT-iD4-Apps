// SPDX-License-Identifier: GPL-3.0-only
// a current page has matching payload files and no obsolete files
const { posixCksum } = require('#nbt/cksum');
const { LANGUAGE } = require('#nbt/language-pack');

async function checkPageUpdate(nbt, { files, words }) {
  const expected = nbt.paths.PAYLOAD.map(name => [name, files[name]]);
  if (words) expected.push([LANGUAGE, words]);
  else if (await nbt.exists(nbt.paths.managedPath(LANGUAGE))) return { current: false };
  for (const [name, data] of expected) {
    const installed = await nbt.payloadChecksum(name);
    if (!installed || installed.size !== data.length || installed.crc !== posixCksum(data)) return { current: false };
  }
  for (const name of nbt.paths.OBSOLETE) {
    if (await nbt.exists(nbt.paths.managedPath(name))) return { current: false };
  }
  return { current: true };
}

module.exports = { checkPageUpdate };
