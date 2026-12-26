// SPDX-License-Identifier: GPL-3.0-only
// Cylinder balance owns its own copy of the diagnostic reader in addition to the HMI files
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('CylinderBalance', 'cylinder-balance', { channels: true });
