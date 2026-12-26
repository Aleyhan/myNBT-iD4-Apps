// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Oil pressure payload
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Oil pressure"', '</pluginApps>'];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="32" imageId="55001"', '<image id="131" model="31">'],
    ranges: [[55000, 55065]] },
};
const validateIdentity = sportIdentity(paths, { label: 'an Oil pressure', etch: '233', page, menu: 'Oil pressure', styles });

module.exports = { validateIdentity };
