// SPDX-License-Identifier: GPL-3.0-only
// installer contract tests for the isolated Favorites plugin (Etch 234)
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const zlib = require('node:zlib');

const paths = require('../paths');
const { validateIdentity } = require('../identity');
const descriptor = require('../descriptor');

function makeZip(entries) {
  const locals = [];
  const centrals = [];
  let offset = 0;
  for (const [name, data] of Object.entries(entries)) {
    const nameBuf = Buffer.from(name, 'utf8');
    const body = Buffer.isBuffer(data) ? data : Buffer.from(data, 'utf8');
    const crc = zlib.crc32(body) >>> 0;
    const local = Buffer.alloc(30 + nameBuf.length);
    local.writeUInt32LE(0x04034b50, 0);
    local.writeUInt16LE(20, 4);
    local.writeUInt32LE(crc, 14);
    local.writeUInt32LE(body.length, 18);
    local.writeUInt32LE(body.length, 22);
    local.writeUInt16LE(nameBuf.length, 26);
    nameBuf.copy(local, 30);
    locals.push(local, body);

    const central = Buffer.alloc(46 + nameBuf.length);
    central.writeUInt32LE(0x02014b50, 0);
    central.writeUInt16LE(20, 4);
    central.writeUInt16LE(20, 6);
    central.writeUInt32LE(crc, 16);
    central.writeUInt32LE(body.length, 20);
    central.writeUInt32LE(body.length, 24);
    central.writeUInt16LE(nameBuf.length, 28);
    central.writeUInt32LE(offset, 42);
    nameBuf.copy(central, 46);
    centrals.push(central);
    offset += local.length + body.length;
  }
  const cdSize = centrals.reduce((n, b) => n + b.length, 0);
  const eocd = Buffer.alloc(22);
  eocd.writeUInt32LE(0x06054b50, 0);
  eocd.writeUInt16LE(Object.keys(entries).length, 8);
  eocd.writeUInt16LE(Object.keys(entries).length, 10);
  eocd.writeUInt32LE(cdSize, 12);
  eocd.writeUInt32LE(offset, 16);
  return Buffer.concat([...locals, ...centrals, eocd]);
}

test('Favorites descriptor isolates plugin under /var/opt/hmi/data/rw/Plugins/Favorites with Etch 234', () => {
  assert.equal(paths.NAME, 'Favorites');
  assert.equal(paths.PREFIX, 'favorites');
  assert.equal(paths.DIRECTORY, '/var/opt/hmi/data/rw/Plugins/Favorites');
  assert.ok(paths.PAYLOAD.includes('nbt_sport'));
  assert.ok(paths.PAYLOAD.includes('nbt_fav_check'));
  assert.ok(paths.PAYLOAD.includes('nbt_log'));
  assert.equal(typeof descriptor.install, 'function');
  assert.equal(typeof descriptor.uninstall, 'function');
});

test('Favorites validateIdentity accepts English payload + Turkish language pack and rejects mismatched menu', () => {
  const assetsDir = path.resolve(__dirname, '../../../../build/favorites/assets');
  if (!fs.existsSync(path.join(assetsDir, 'Favorites.xml'))) return;
  const files = {
    'libFavorites.so': Buffer.from('Favorites\0favorites-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0'),
    'Favorites.manifest': fs.readFileSync(path.join(assetsDir, 'Favorites.manifest')),
    'Favorites.xml': fs.readFileSync(path.join(assetsDir, 'Favorites.xml')),
    'Favorites_ALL_Texts.zip': fs.readFileSync(path.join(assetsDir, 'Favorites_ALL_Texts.zip')),
    'Favorites_ALL_Images.zip': fs.readFileSync(path.join(assetsDir, 'Favorites_ALL_Images.zip')),
  };
  assert.equal(validateIdentity(files), 'default');

  const trWords = Buffer.from('tr\nFavorites\tFavoriler\n', 'utf8');
  const trFiles = { ...files, 'Favorites_ALL_Texts.zip': makeZip({ 'en-UK.txt': '100000=en-UK\n1=Favoriler\n' }) };
  assert.equal(validateIdentity(trFiles, trWords), 'default');

  const badTexts = { ...files, 'Favorites_ALL_Texts.zip': makeZip({ 'en-UK.txt': '100000=en-UK\n1=WrongApp\n' }) };
  assert.throws(() => validateIdentity(badTexts), /not a Favorites file/);
});
