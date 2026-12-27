// SPDX-License-Identifier: GPL-3.0-only
// distinguish the Petrol Dashboard page from other Sport pages
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Petrol Dashboard"', '</pluginApps>'];
const styles = {
  basic: { marks: ['<imageIdModel id="31" imageId="55000"', '<imageIdModel id="90" imageId="55298"'],
    ranges: [[55000, 56098]] },
};
const validateIdentity = sportIdentity(paths, { label: 'a Petrol Dashboard', etch: '229', page, menu: 'Petrol Dashboard', styles });

module.exports = { validateIdentity };
