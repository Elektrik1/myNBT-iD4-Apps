// SPDX-License-Identifier: GPL-3.0-only
// the gearbox and the engine chosen in the window decide which files get installed and looked at for an update
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { basename, join, resolve } = require('node:path');
const { test } = require('node:test');

const handlers = new Map();
const ipcMain = { handle: (name, fn) => handlers.set(name, fn) };
require.cache[require.resolve('electron')] = { loaded: true, exports: { ipcMain } };
// the demo head unit cannot answer which engine it has
require.cache[require.resolve('#nbt/table-check')] = { loaded: true, exports: { checkEngineTable: async () => {} } };
const { discoverApps } = require('#main/apps');
const { consentStore } = require('#main/consent');
const { registerHandlers } = require('#main/ipc');

const root = resolve(__dirname, '../..');
const temperatures = discoverApps(root).get('engine-temperatures');
const names = ['basic', 'gauges', 'bars', 'classic'].flatMap(style => [style, style + '-manual']);

async function setup(t, base = temperatures) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'gearbox-'));
  t.after(() => fs.rm(folder, { recursive: true, force: true }));
  await consentStore(folder).accept();
  const unit = { loaded: null, style: null, dids: null };
  const app = { ...base,
    remote: () => ({ readChannels: async () => unit.dids }),
    async loadPayload(from) {
      const name = basename(from);
      const files = { 'scales.cfg': Buffer.from('rpm=8000\nnm=700\n') };
      return { providers: new Map(), files, style: unit.wrong ?? (names.includes(name) ? name : 'basic') };
    },
    async checkUpdate(_nbt, pack) {
      unit.loaded = pack.style;
      unit.checked = pack.files['scales.cfg'].toString();
      return { current: true };
    },
    install: async (_nbt, _providers, files, _log, _progress, settings) =>
      Object.assign(unit, settings, { sent: files['scales.cfg'].toString() }) };
  const lines = [];
  registerHandlers({ root, payload: 'payload', userData: folder, apps: new Map([[app.id, app]]), downloads: {},
    adapters: () => [], journal: { write: line => lines.push(line), failure() {}, watch: session => session },
    manage: () => ({ status: () => ({ installed: true }), write: async (_operation, run) => run() }),
    connectHeadUnit: require('#tools/demo/head-unit').connect });
  const frame = {};
  const call = (name, args) => handlers.get('installer:' + name)(
    { senderFrame: frame, sender: { mainFrame: frame, send() {}, isDestroyed: () => false } }, args);
  await call('connect', { host: '169.254.199.99', port: 22, user: 'root', password: 'test-password' });
  const operate = (operation, style, dids) =>
    call('operate', { id: app.id, operation, style, ...(dids && { settings: { dids } }) });
  const installed = () => lines.filter(line => line.startsWith('Style: ')).at(-1)?.slice(7);
  return { unit, operate, installed };
}

test('Manual gearbox installs the manual version of the style, any other choice the usual one', async t => {
  const { unit, operate, installed } = await setup(t);
  for (const style of ['basic', 'gauges', 'bars', 'classic']) {
    for (const [gearbox, name] of [['manual', style + '-manual'], ['GSB231', style], ['', style]]) {
      const dids = { 12: 'MEVD172', 18: gearbox };
      assert.equal((await operate('install', style, dids)).error, undefined);
      assert.equal(installed(), name);
      assert.deepEqual([unit.style, unit.dids], [style, dids]);
      // an update goes by what is installed, and the window sends no choice for it
      assert.deepEqual(await operate('check-update', style), { value: { current: true } });
      assert.equal(unit.loaded, name);
    }
  }
});

test('files for the other gearbox are refused', async t => {
  const { unit, operate } = await setup(t);
  unit.wrong = 'bars';
  assert.match((await operate('install', 'bars', { 12: '', 18: 'manual' })).error, /for another gearbox/);
  unit.wrong = 'bars-manual';
  assert.match((await operate('install', 'bars', { 12: '', 18: '' })).error, /for another gearbox/);
  assert.equal(unit.style, null);
});

test('a diesel is sent the 6000 RPM file, at install and at the next update check', async t => {
  const { unit, operate } = await setup(t, discoverApps(root).get('boost-sport'));
  for (const [table, rpm] of [['D72N47A0', 6000], ['MEVD172', 8000]]) {
    assert.equal((await operate('install', 'basic', { 12: table })).error, undefined);
    assert.equal(unit.sent, 'rpm=' + rpm + '\nnm=700\n');
    assert.deepEqual(await operate('check-update', 'basic'), { value: { current: true } });
    assert.equal(unit.checked, unit.sent);
  }
});
