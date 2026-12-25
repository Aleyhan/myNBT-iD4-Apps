// SPDX-License-Identifier: GPL-3.0-only
// the MHD page's own plugin, reader, program and log paths
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('MhdControl', 'mhd', { programs: { nbt_mhd: ['/fs/ram3/mhd-outcome\0'] } });
