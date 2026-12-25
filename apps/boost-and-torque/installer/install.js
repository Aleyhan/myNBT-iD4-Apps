// SPDX-License-Identifier: GPL-3.0-only
// reject mismatched dials before sending any command
const operations = require('#nbt/page-install');
const { validateIdentity } = require('./identity');

async function install(nbt, providers, files, log, progress, settings) {
  validateIdentity(files, settings?.words);
  return operations.install(nbt, providers, files, log, progress, settings);
}

module.exports = { ...operations, install };
