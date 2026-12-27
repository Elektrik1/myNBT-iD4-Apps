// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Petrol Dashboard package and of the choices behind its two buttons
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const { helper, logger, zip } = require('#tools/fake-sport');
const app = require('../descriptor');
const { match, prepareFiles } = require('../channels');
const { DIRECTORY, LIBRARY, LOGS, MANIFEST, PAYLOAD, managedPath } = require('../paths');
const { stage } = require('../stage');
const quiet = () => {};
const N55 = { '12': 'MEVD172Y', '18': 'GSB231' };
const XML = '<pluginApps><pluginApp text="Petrol Dashboard"><imageIdModel id="31" imageId="55000"/>' +
  '<imageIdModel id="90" imageId="55298"/><image id="131" model="31"></image></pluginApp></pluginApps>';

test('the Manager lists the app with its author, its needs and the open MultiMap button', () => {
  const root = join(__dirname, '../../../..');
  const entry = discoverApps(root).get('my-dash');
  const card = require('../../app.json');
  assert.equal(entry.name, 'Petrol Dashboard');
  assert.deepEqual(card.authors, [{ name: 'Elektrik1', github: 'Elektrik1' }]);
  for (const word of [/MHD\+/, /xDelete Live/, /MultiMap switching: TBD/]) assert.match(card.description, word);
  assert.ok(require(join(root, 'package.json')).build.files.includes(card.image));
});

async function setup(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'my-dash-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  const images = {};
  for (let id = 55000; id <= 56098; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  const written = {
    'MyDash.xml': XML,
    'MyDash_ALL_Texts.zip': zip({ 'de.txt': '100000=de\n1=Petrol Dashboard\n2=Petrol Dashboard\n' }),
    'MyDash_ALL_Images.zip': zip(images),
    nbt_sport: helper('my-dash'),
    nbt_log: logger(),
    nbt_switch: helper('', '/fs/ram3/my-dash-outcome\0'),
    [LIBRARY]: Buffer.concat([elf(['pluginAppInfo'], ['app_export', 'core_export']),
      Buffer.from('MyDash\0my-dash-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]),
    'symbols.txt': 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n',
  };
  for (const [name, data] of Object.entries(written)) await fs.writeFile(join(root, name), data);
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  const target = join(root, 'staged');
  await stage(root, target);
  const { providers, files } = await app.loadPayload(target, true);
  const remote = app.remote(unit);
  const install = dids => app.install(remote, providers, files, quiet, () => {}, dids && { dids });
  return { directory: unit.path(DIRECTORY), unit, remote, install, files };
}

test('it installs only into its own folder and starts none of its programs', async t => {
  const { directory, unit, install, files, remote } = await setup(t);
  assert.equal(DIRECTORY, '/var/opt/hmi/data/rw/Plugins/MyDash');
  await install(N55);
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels', 'channels.sgbd'].sort());
  for (const name of PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
  assert.ok(unit.sent.some(c => c.startsWith("chmod 0755 '" + managedPath('nbt_switch') + ".tmp'")));
  assert.ok(unit.sent.every(c => !/--once|LD_LIBRARY_PATH|nbt_switch (flap|drive)/.test(c)));
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
});

test('another app\'s files are refused before any command', async t => {
  const { unit, install, files } = await setup(t);
  const wrong = { [MANIFEST]: ['<id>229</id>', '<id>216</id>'], 'MyDash.xml': ['text="Petrol Dashboard"', 'text="xDrive"'] };
  for (const [name, [from, to]] of Object.entries(wrong)) {
    const good = files[name];
    files[name] = Buffer.from(good.toString().replace(from, to));
    await assert.rejects(install(N55), /is not a Petrol Dashboard file|is damaged/);
    files[name] = good;
  }
  files.nbt_switch = helper();
  await assert.rejects(install(N55), /nbt_switch/);
  assert.deepEqual(unit.sent, []);
});

test('both buttons are off until their tool is chosen, and the choices are kept', async t => {
  const { directory, install, remote } = await setup(t);
  const lines = async () => (await fs.readFile(join(directory, 'channels'), 'utf8')).trimEnd().split('\n');
  await install(N55);
  assert.equal((await lines()).length, 16);
  assert.equal((await lines())[12], '-');
  assert.equal((await app.status(remote, quiet)).dids.drive_control, '');
  await install({ ...N55, flap_control: 'mhd', drive_control: 'xdelete' });
  assert.equal((await lines())[12], '19 400B 1 1 1 0 0 at:10/20');
  const { dids } = await app.status(remote, quiet);
  assert.deepEqual(dids, { ...N55, flap_control: 'mhd', drive_control: 'xdelete', gearbox_type: '' });
});

test('with a manual gearbox its temperature is not read', async t => {
  const { directory, install, remote } = await setup(t);
  const line = async () => (await fs.readFile(join(directory, 'channels'), 'utf8')).split('\n')[9];
  await install(N55);
  assert.match(await line(), /^18 /);
  await install({ ...N55, gearbox_type: 'manual' });
  assert.equal(await line(), '-');
  const { dids } = await app.status(remote, quiet);
  assert.equal(dids.gearbox_type, 'manual');
  assert.equal(dids['18'], '');
});

test('a button without an engine table, an unknown choice and edited files are refused', () => {
  assert.throws(() => prepareFiles({ flap_control: 'mhd' }), /engine control unit table/);
  assert.throws(() => prepareFiles({ '18': 'GSB231', gearbox_type: 'manual' }), /engine control unit table/);
  assert.throws(() => prepareFiles({ ...N55, drive_control: 'other' }), /Unknown choice/);
  assert.equal(prepareFiles({}).channels, null);
  const { channels, tables } = prepareFiles({ ...N55, flap_control: 'mhd' });
  assert.equal(match(channels.toString(), tables.toString()).flap_control, 'mhd');
  assert.equal(match(channels.toString(), 'not json'), null);
});

test('the page and nbt_switch name the same RAM files as the Manager', async () => {
  const header = await fs.readFile(join(__dirname, '../../ram_files.h'), 'utf8');
  for (const path of [LOGS.LOG, LOGS.READER, '/fs/ram3/my-dash-outcome', '/fs/ram3/mynbt-manager.lock']) {
    assert.ok(header.includes('"' + path + '"'), path);
  }
});
