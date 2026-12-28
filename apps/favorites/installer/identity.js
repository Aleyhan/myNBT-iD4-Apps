// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Favorites payload (Etch 234, hybrid 58/60 layout)
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Favorites"', '</pluginApps>'];
const marks = ['<imageIdModel id="31" imageId="55000"', '<image id="131" model="31">',
  '<raDataModel id="220"', '<label id="320" model="220"'];
const ranges = [[55000, 55003], [55010, 55036], [55040, 55066], [55070, 55096],
  [55100, 55126], [55130, 55156], [55160, 55178], [55180, 55182], [55190, 55193], [55199, 55205]];

const validateIdentity = sportIdentity(paths, {
  label: 'a Favorites',
  etch: '234',
  page,
  menu: 'Favorites',
  styles: { default: { marks, ranges } },
});

module.exports = { validateIdentity };
