// SPDX-License-Identifier: GPL-3.0-only
// distinguish the MHD page from other Sport pages
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="MHD"', '</pluginApps>'];
const styles = {
  basic: { marks: ['<imageIdModel id="200" imageId="55000"', '<imageIdModel id="201" imageId="55004"'], ranges: [[55000, 55004]] },
};
const validateIdentity = sportIdentity(paths, { label: 'the MHD page', etch: '229', page, menu: 'MHD', styles });

module.exports = { validateIdentity };
