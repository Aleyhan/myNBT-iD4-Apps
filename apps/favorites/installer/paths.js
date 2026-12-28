// SPDX-License-Identifier: GPL-3.0-only
// isolated install paths for Favorites under /var/opt/hmi/data/rw/Plugins/Favorites
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('Favorites', 'favorites', {
  channels: false,
  programs: { nbt_fav_check: ['favorites-status\0'] },
});
