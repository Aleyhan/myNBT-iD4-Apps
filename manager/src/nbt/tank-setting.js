// SPDX-License-Identifier: GPL-3.0-only
// the size of the car's fuel tank in litres, one number in the app's folder; iDrive does not tell it
const { InstallError } = require('./errors');

const FILE = 'tank';
const LITRES = [50, 51, 52, 57, 60, 61, 63, 65, 67, 68, 70, 80, 82, 85];
const label = litres => litres + ' L (' + (litres / 3.785411784).toFixed(1) + ' gal)';
const FIELD = {
  key: FILE, label: 'Fuel tank', value: '',
  options: [{ value: '', label: 'Not set' }, ...LITRES.map(litres => ({ value: String(litres), label: label(litres) }))],
  tip: 'The size of your tank, for a full bar. The owner\'s manual has it.',
};

const known = text => LITRES.some(litres => String(litres) === text);

// the window sends the fields as settings.dids: undefined keeps what the NBT has, null removes it
function prepare(settings = {}) {
  const chosen = (settings?.dids ?? settings)?.[FILE];
  if (chosen == null) return undefined;
  if (chosen === '') return null;
  if (!known(String(chosen))) throw new InstallError('Unknown tank size: ' + chosen);
  return Buffer.from(chosen + '\n');
}

function parse(data) {
  const text = data?.toString('latin1').replace(/\n$/, '');
  return known(text) ? text : '';
}

module.exports = { FILE, FIELD, prepare, parse };
