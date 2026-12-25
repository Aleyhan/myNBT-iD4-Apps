// SPDX-License-Identifier: GPL-3.0-only
// unpacks a zip archive completely, so a damaged one is noticed before it reaches the head unit, and exchanges entries
const { crc32, inflateRawSync } = require('node:zlib');

const LIMIT = 65536;

function entries(data, limit = LIMIT, largest = LIMIT) {
  const end = data.length - 22;
  if (data.length > limit) throw new Error('too large');
  if (end < 0 || data.readUInt32LE(end) !== 0x06054b50) throw new Error('no end record');
  const count = data.readUInt16LE(end + 10);
  let entry = data.readUInt32LE(end + 16);
  const files = new Map();
  let remaining = limit * 3;
  for (let i = 0; i < count; ++i) {
    if (data.readUInt32LE(entry) !== 0x02014b50) throw new Error('damaged directory');
    const method = data.readUInt16LE(entry + 10);
    const packed = data.readUInt32LE(entry + 20);
    const name = data.toString('latin1', entry + 46, entry + 46 + data.readUInt16LE(entry + 28));
    const local = data.readUInt32LE(entry + 42);
    if (data.readUInt32LE(local) !== 0x04034b50 || (method !== 0 && method !== 8)) throw new Error('damaged entry');
    const start = local + 30 + data.readUInt16LE(local + 26) + data.readUInt16LE(local + 28);
    if (start + packed > end) throw new Error('entry past the directory');
    const stored = data.subarray(start, start + packed);
    const contents = method === 8 ? inflateRawSync(stored, { maxOutputLength: largest }) : stored;
    if (contents.length !== data.readUInt32LE(entry + 24) || crc32(contents) !== data.readUInt32LE(entry + 16)) {
      throw new Error('checksum of ' + name);
    }
    remaining -= contents.length;
    if (remaining < 0) throw new Error('expanded archive too large');
    if (files.has(name)) throw new Error('two entries named ' + name);
    files.set(name, contents);
    entry += 46 + data.readUInt16LE(entry + 28) + data.readUInt16LE(entry + 30) + data.readUInt16LE(entry + 32);
  }
  if (entry !== end) throw new Error('directory size');
  return files;
}

// each entry of the directory: its name, its own record and its local record with the packed contents
function records(data) {
  const end = data.length - 22;
  const list = [];
  let entry = data.readUInt32LE(end + 16);
  for (let i = data.readUInt16LE(end + 10); i; --i) {
    const local = data.readUInt32LE(entry + 42);
    const start = local + 30 + data.readUInt16LE(local + 26) + data.readUInt16LE(local + 28);
    const next = entry + 46 + data.readUInt16LE(entry + 28) + data.readUInt16LE(entry + 30) + data.readUInt16LE(entry + 32);
    list.push({ name: data.toString('latin1', entry + 46, entry + 46 + data.readUInt16LE(entry + 28)),
      record: data.subarray(entry, next), local: data.subarray(local, start + data.readUInt32LE(entry + 20)) });
    entry = next;
  }
  return list;
}

// The archive with the entries of another one in place of its own of the same names. Nothing is packed again, so the
// same two archives always give the same bytes.
function replaceEntries(data, others, limit = 900000) {
  entries(data, limit);
  entries(others, limit);
  const own = records(data);
  const changed = new Map(records(others).map(entry => [entry.name, entry]));
  for (const name of changed.keys()) if (!own.some(entry => entry.name === name)) throw new Error('no entry ' + name);
  const locals = [], directory = [];
  let offset = 0;
  for (const entry of own) {
    const { record, local } = changed.get(entry.name) ?? entry;
    const listed = Buffer.from(record);
    listed.writeUInt32LE(offset, 42);
    offset += local.length;
    locals.push(local);
    directory.push(listed);
  }
  const size = directory.reduce((sum, record) => sum + record.length, 0);
  const end = Buffer.from(data.subarray(data.length - 22));
  end.writeUInt32LE(size, 12);
  end.writeUInt32LE(offset, 16);
  return Buffer.concat([...locals, ...directory, end]);
}

module.exports = { entries, replaceEntries };
