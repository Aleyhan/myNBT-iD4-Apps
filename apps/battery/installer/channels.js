// SPDX-License-Identifier: GPL-3.0-only
// the values the Battery page reads, in the order of its reader table in reader/files.cpp; none until an engine's table
// is chosen
const { sportChannels } = require('#nbt/sport-channels');

module.exports = sportChannels(['battery_voltage', 'battery_current', 'battery_temp', 'alternator_current',
  'voltage_wanted', 'rest_80ma', 'rest_200ma', 'rest_1000ma'], { '12': '' });
