// SPDX-License-Identifier: GPL-3.0-only
// the car's framework libraries cannot be part of the project, so these export what the built pages import
const fs = require('node:fs/promises');
const { elf } = require('#tools/fake-payload');

async function framework(manager, root, ids) {
  for (const name of ['libAppFramework.A.so', 'libCoreFramework.A.so']) {
    const symbols = new Set();
    for (const id of ids) {
      const map = await fs.readFile(`${root}/build/payload/${id}/symbols.txt`, 'utf8');
      for (const line of map.split(/\r?\n/)) if (line.startsWith(name + ' ')) symbols.add(line.slice(name.length + 1));
    }
    await manager.shell(`cat > /opt/hmi/lib/${name}`, elf([...symbols]));
  }
}

module.exports = { framework };
