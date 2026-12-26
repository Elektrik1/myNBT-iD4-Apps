// SPDX-License-Identifier: GPL-3.0-only
// the look of an app: its folder in the build, the word kept on the head unit and the pictures in app.json
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { test } = require('node:test');
const { fileURLToPath } = require('node:url');
const { discoverApps } = require('#main/apps');
const { STYLES, chosenPayload, chosenStyle, parseStyle, payloads, prepareStyle, styleFolder } = require('#nbt/style-choice');

const root = resolve(__dirname, '../..');
const app = { styles: [{ id: 'basic' }, { id: 'bars' }] };

test('the default style lies in the app\'s folder, another one inside it', () => {
  assert.equal(chosenStyle(app), 'basic');
  assert.equal(styleFolder(app, 'payload'), 'payload');
  assert.equal(styleFolder(app, 'payload', 'basic'), 'payload');
  assert.equal(styleFolder(app, 'payload', 'bars'), join('payload', 'bars'));
  assert.equal(styleFolder({}, 'payload', 'bars'), 'payload');
  for (const style of ['../bars', 'gauges', '']) assert.throws(() => styleFolder(app, 'payload', style), /Unknown style/);
});

test('Manual gearbox chooses the other payload of the same style; every other choice the usual one', () => {
  const temperatures = discoverApps(root).get('engine-temperatures');
  assert.ok(temperatures.manualGearbox);
  const manual = { 12: 'MEVD172', 18: 'manual' };
  assert.equal(chosenPayload(temperatures, 'bars', manual), 'bars-manual');
  assert.equal(chosenPayload(temperatures, undefined, manual), 'basic-manual');
  assert.equal(styleFolder(temperatures, 'payload', 'basic', manual), join('payload', 'basic-manual'));
  for (const dids of [undefined, null, {}, { 18: '' }, { 18: 'GSB231' }, { 12: 'manual' }]) {
    assert.equal(chosenPayload(temperatures, 'bars', dids), 'bars');
    assert.equal(styleFolder(temperatures, 'payload', 'basic', dids), 'payload');
  }
  assert.throws(() => chosenPayload(temperatures, 'bars-manual', manual), /Unknown style/);
  assert.equal(chosenPayload(app, 'bars', manual), 'bars');
  assert.deepEqual(payloads(temperatures).map(({ style, dids }) => chosenPayload(temperatures, style, dids)),
    STYLES.flatMap(style => [style, style + '-manual']));
  assert.deepEqual(payloads({}), [{ style: undefined }]);
  assert.deepEqual(payloads(app).map(({ style }) => style), ['basic', 'bars']);
});

test('one word is written and read back; anything else is an unknown style', () => {
  for (const style of STYLES) assert.equal(parseStyle(prepareStyle({ style })), style);
  assert.equal(prepareStyle({}), null);
  assert.equal(prepareStyle(), null);
  for (const style of ['neon', '', 'bars\nrm', '../bars']) assert.throws(() => prepareStyle({ style }), /Unknown style/);
  for (const data of [null, '', 'bars now\n', 'BARS\n', 'bars\n\n']) assert.equal(parseStyle(data && Buffer.from(data)), null);
});

test('every style of an app has its folder, and a picture of its own', async () => {
  const styled = [...discoverApps(root).values()].filter(({ styles }) => styles);
  assert.ok(styled.length);
  const pictures = new Set();
  for (const { id, image, styles, manualGearbox } of styled) {
    assert.equal(styles[0].image, image, id);
    for (const { id: style, image: picture } of styles) {
      await fs.access(join(root, 'apps', id, style, 'layout.py'));
      pictures.add((await fs.readFile(fileURLToPath(picture))).toString('base64'));
    }
    assert.ok(styles.every(({ manualImage }) => Boolean(manualImage) === manualGearbox), id);
    for (const { manualImage } of styles.filter(entry => entry.manualImage)) {
      pictures.add((await fs.readFile(fileURLToPath(manualImage))).toString('base64'));
    }
  }
  assert.equal(pictures.size, styled.flatMap(app => payloads(app)).length);
});
