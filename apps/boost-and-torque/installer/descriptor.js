// SPDX-License-Identifier: GPL-3.0-only
const { BoostAndTorqueNbt } = require('./remote');
const { validateIdentity } = require('./identity');
const { loadPayload } = require('./payload');
const operations = require('./install');
const diagnostics = require('./diagnostics');
const { PAYLOAD } = require('./paths');
const { TABLE_FIELD, detectTable } = require('./dids');
const { FIELD } = require('#nbt/units-setting');

module.exports = {
  fileCount: PAYLOAD.length,
  settingsFields: [TABLE_FIELD, FIELD],
  fromProfile: detectTable,
  manualChoices: false,
  remote: transport => new BoostAndTorqueNbt(transport),
  loadPayload,
  validatePayload: (files, _providers, words) => validateIdentity(files, words),
  ...operations,
  ...diagnostics,
};
