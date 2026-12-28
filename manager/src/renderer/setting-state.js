// SPDX-License-Identifier: GPL-3.0-only
// what stands next to a setting: the control unit found in the car, or the value the head unit has now
(function (root) {
  const nameOf = (options, value) => options.find(option => option.value === value)?.label ?? value;

  // suggestion: what the detection found for the app; unit: the control unit behind this setting; saved: on the head unit
  function settingState({ key, options }, { chosen, saved, suggestion, unit }) {
    const found = suggestion?.settings[key];
    if (found === '') {
      return { text: unit?.status === 'known' ? 'No values for ' + unit.name : 'Unknown unit ' + (unit?.index ?? ''), tone: 'bad' };
    }
    if (found !== undefined && found !== chosen) return { text: 'Use detected: ' + found, use: found };
    if (found !== undefined) {
      const before = suggestion.replaced?.[key];
      return { text: 'Detected' + (before ? ', was ' + before : ''), tone: 'good' };
    }
    return saved === undefined || saved === chosen ? { text: '' } : { text: 'On the NBT: ' + nameOf(options, saved) };
  }

  if (typeof module === 'object' && module.exports) module.exports = { settingState };
  else Object.assign(root, { settingState });
})(this);
