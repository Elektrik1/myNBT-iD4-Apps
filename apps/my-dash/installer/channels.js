// SPDX-License-Identifier: GPL-3.0-only
// the values the Petrol Dashboard page reads, in the order of dash::Channel, and the tools behind its two buttons, and the gearbox
const { InstallError } = require('#nbt/errors');
const { sportChannels } = require('#nbt/sport-channels');

const base = sportChannels(['boost_abs', 'boost_target', 'rail_actual', 'rail_target', 'lambda_actual',
  'lambda_target', 'charge_air', 'ambient', 'oil_sensor', 'gearbox_oil'], { '12': '', '18': '' });

// what the profiles do not have, from the same table of the N55's MEVD17.2: battery voltage at its sensor, exhaust flap,
// coolant target, oil pressure and its target in hPa; the transfer case line comes between them
const N55 = ['12 586A 2 0.00025 1 6 0', '12 4A65 1 1 1 0 0', '12 4310 2 0.01 1 0 1', '12 586F 2 1 1 0 1',
  '12 5862 2 1 1 0 0'];
const MORE = { MEVD172Y: N55 };
const NONE = N55.map(() => '-');
// xDelete Live's mode
const DRIVE = '19 400B 1 1 1 0 0 at:10/20';

const CONTROLS = [
  { key: 'flap_control', label: 'Exhaust flap button', value: '',
    options: [{ value: '', label: 'Off' }, { value: 'mhd', label: 'MHD+ is flashed' }],
    tip: 'The button uses the flap function that MHD+ adds to the engine control unit. Without it, leave this off.' },
  { key: 'drive_control', label: 'AWD mode button', value: '',
    options: [{ value: '', label: 'Off' }, { value: 'xdelete', label: 'xDelete Live is flashed' }],
    tip: 'The button uses the modes that xDelete Live adds to the transfer case. Without it, leave this off.' },
  { key: 'gearbox_type', label: 'Gearbox', value: '',
    options: [{ value: '', label: 'Automatic' }, { value: 'manual', label: 'Manual' }],
    tip: 'A manual gearbox reports no temperature. The page then shows charge air with a bar in its place.' },
];
const settingsFields = [...base.settingsFields, ...CONTROLS];
const defaults = Object.fromEntries(settingsFields.map(({ key, value }) => [key, value]));

function controls(settings) {
  return Object.fromEntries(CONTROLS.map(({ key, label, options }) => {
    const chosen = String(settings[key] ?? '');
    if (!options.some(({ value }) => value === chosen)) throw new InstallError('Unknown choice for ' + label + ': ' + chosen);
    return [key, chosen];
  }));
}

function prepareFiles(settings = {}) {
  const given = settings?.dids ?? settings ?? {};
  const chosen = controls(given);
  const files = base.prepareFiles(chosen.gearbox_type ? { ...given, '18': '' } : given);
  if (!files.channels) {
    if (Object.values(chosen).some(Boolean)) {
      throw new InstallError('Choose the engine control unit table before a button or a manual gearbox. Detect control units picks it.');
    }
    return files;
  }
  const [volts, flap, ...rest] = MORE[given['12']] ?? NONE;
  const lines = [volts, flap, chosen.drive_control ? DRIVE : '-', ...rest];
  return {
    channels: Buffer.concat([files.channels, Buffer.from(lines.join('\n') + '\n')]),
    // the page and nbt_switch read the two choices from here
    tables: Buffer.from(JSON.stringify({ ...JSON.parse(files.tables), ...chosen }) + '\n'),
  };
}

// the choices an install left; null when its files are not what they give
function match(text, tables) {
  if (text == null) return { ...defaults };
  try {
    const chosen = JSON.parse(tables);
    return prepareFiles(chosen).tables?.toString() === tables ? chosen : null;
  } catch {
    return null;
  }
}

module.exports = { ...base, settingsFields, settingsTitle: 'Control unit tables and buttons',
  settingsNote: base.settingsNote + ' Petrol engines only. The buttons need MHD+ and xDelete Live in the car. ' +
    'MultiMap switching: TBD.',
  prepare: settings => prepareFiles(settings).channels, prepareFiles, match };
