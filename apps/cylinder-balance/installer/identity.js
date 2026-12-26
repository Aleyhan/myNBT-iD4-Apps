// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Cylinder balance payload
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Cylinder balance"', '</pluginApps>'];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="33" imageId="55002"', '<image id="133" model="33">'],
    ranges: [[55000, 55043]] },
};
const validateIdentity = sportIdentity(paths, { label: 'a Cylinder balance', etch: '232', page, menu: 'Cylinder balance',
  styles });

module.exports = { validateIdentity };
