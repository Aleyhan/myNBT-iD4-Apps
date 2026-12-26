// SPDX-License-Identifier: GPL-3.0-only
// the values the Cylinder balance page reads, in the order of its reader table in reader/files.cpp: a place for each
// cylinder, which an engine fills with its own kind of reading, and how many cylinders a diesel has
const { sportChannels } = require('#nbt/sport-channels');

// a diesel has six at most
const kinds = i => i <= 6 ? ['correction_', 'roughness_', 'segment_'] : ['roughness_', 'segment_'];
const places = [1, 2, 3, 4, 5, 6, 7, 8].map(i => kinds(i).map(kind => kind + i));

module.exports = sportChannels([...places, 'cylinders'], { '12': '' }, { maxBytes: 4 });
