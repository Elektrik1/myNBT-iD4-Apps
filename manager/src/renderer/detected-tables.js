// SPDX-License-Identifier: GPL-3.0-only
// the tables of the detected control units take the place of others, also of those chosen by hand
(function (root) {
  // replaced names the tables that had been chosen and were of another control unit
  function useDetected(current, found, defaults) {
    const values = { ...current };
    const replaced = [];
    for (const [key, table] of Object.entries(found)) {
      const chosen = current[key] !== defaults[key];
      // a control unit without a table in this version leaves the choice alone, unless that says there is no such unit
      if (current[key] === table || (chosen && !table && current[key] !== 'manual')) continue;
      if (chosen) replaced.push(current[key]);
      values[key] = table;
    }
    return { values, replaced, changed: Object.keys(found).some(key => values[key] !== current[key]) };
  }

  // what was chosen before Connect goes over the values of the head unit; a field left on its default does not
  function keepChosen(typed, saved, defaults) {
    const chosen = Object.entries(typed).filter(([key, value]) => value !== defaults[key] && value !== saved[key]);
    return chosen.length ? { ...saved, ...Object.fromEntries(chosen) } : null;
  }

  if (typeof module === 'object' && module.exports) module.exports = { keepChosen, useDetected };
  else Object.assign(root, { keepChosen, useDetected });
})(this);
