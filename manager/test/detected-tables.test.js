// SPDX-License-Identifier: GPL-3.0-only
// which tables the window takes from a detection and which it leaves
const assert = require('node:assert/strict');
const { test } = require('node:test');
const temperatures = require('../../apps/engine-temperatures/installer/channels');
const { profilesFor } = require('#nbt/profiles');
const { keepChosen, useDetected } = require('../src/renderer/detected-tables.js');

const NONE = { 12: '', 18: '' };

test('detection fills tables nobody has chosen', () => {
  assert.deepEqual(useDetected(NONE, { 12: 'S55', 18: 'GSB231' }, NONE),
    { values: { 12: 'S55', 18: 'GSB231' }, replaced: [], changed: true });
});

test('the table of another engine gives way to the detected one and is named', () => {
  const current = { 12: 'D73N57E0', 18: 'GKEB23TU', units: 'imperial' };
  assert.deepEqual(useDetected(current, { 12: 'D70BX7A0', 18: 'GKEB23TU' }, NONE),
    { values: { 12: 'D70BX7A0', 18: 'GKEB23TU', units: 'imperial' }, replaced: ['D73N57E0'], changed: true });
  assert.equal(current[12], 'D73N57E0');
});

test('the right table already in place asks for no new installation', () => {
  const current = { 12: 'D70BX7A0', 18: '' };
  assert.deepEqual(useDetected(current, { 12: 'D70BX7A0' }, NONE), { values: current, replaced: [], changed: false });
});

test('a choice stays when the control unit did not answer or has no table here', () => {
  const current = { 12: 'MEVD172Y', 18: 'GSB231' };
  assert.deepEqual(useDetected(current, { 12: '' }, NONE), { values: current, replaced: [], changed: false });
});

test('a gearbox that answers without a table here ends the choice Manual gearbox', () => {
  assert.deepEqual(useDetected({ 12: 'MEVD172', 18: 'manual' }, { 12: 'MEVD172', 18: '' }, NONE),
    { values: { 12: 'MEVD172', 18: '' }, replaced: ['manual'], changed: true });
  const refused = profilesFor([{ status: 'refused', ecu: '18' }, { status: 'refused', ecu: '12' }]);
  assert.deepEqual(temperatures.fromProfile(refused).settings, { 18: '' });
});

test('a choice made before Connect goes over the values of the head unit, a default does not', () => {
  const saved = { 12: 'MEVD172', 18: 'GSB231' };
  assert.deepEqual(keepChosen({ 12: '', 18: 'manual' }, saved, NONE), { 12: 'MEVD172', 18: 'manual' });
  assert.equal(keepChosen({ 12: '', 18: 'GSB231' }, saved, NONE), null);
  assert.equal(keepChosen(NONE, saved, NONE), null);
});
