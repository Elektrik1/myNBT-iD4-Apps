// SPDX-License-Identifier: GPL-3.0-only
// the look an app was installed with. Each is a payload of its own; the word in the app's folder tells the Manager which.
const { join } = require('node:path');
const { InstallError } = require('./errors');
const { GEARBOX, MANUAL } = require('./gearbox');

const STYLE = 'style';
const STYLES = ['basic', 'gauges', 'bars', 'classic'];

// the first style of app.json is the default; an app with a single look has no list
function chosenStyle(app, style) {
  if (!app.styles) return null;
  const found = style == null ? app.styles[0] : app.styles.find(({ id }) => id === style);
  if (!found) throw new InstallError('Unknown style: ' + style);
  return found.id;
}

// the payload for a style and the chosen control unit tables: an app with manualGearbox in app.json has a second one of
// each style, for Manual gearbox
function chosenPayload(app, style, dids) {
  const chosen = chosenStyle(app, style);
  return app.manualGearbox && dids?.[GEARBOX] === MANUAL ? chosen + '-manual' : chosen;
}

// DDE tables are the diesels: D and a digit, unlike the petrol DME_ and DME8 ones
const DIESEL_ENGINE = /^D\d/;

// an app with diesel in app.json draws engine speed to 6000 on a diesel; any other engine, or none, keeps the files
function enginePayload(app, pack, dids) {
  if (!app.diesel || !DIESEL_ENGINE.test(dids?.['12'])) return pack;
  const scales = pack.files['scales.cfg'].toString('latin1').replace(/^rpm=\d+/, 'rpm=6000');
  return { ...pack, files: { ...pack.files, 'scales.cfg': Buffer.from(scales, 'latin1') } };
}

// the default style lies in the app's payload folder and every other payload in a folder of its own inside it
function styleFolder(app, folder, style, dids) {
  const chosen = chosenPayload(app, style, dids);
  return chosen === null || chosen === app.styles[0].id ? folder : join(folder, chosen);
}

// every payload of an app, as the style and the tables that choose it
function payloads(app) {
  const styles = (app.styles ?? [{}]).map(({ id: style }) => ({ style }));
  return app.manualGearbox ? styles.flatMap(entry => [entry, { ...entry, dids: { [GEARBOX]: MANUAL } }]) : styles;
}

function prepareStyle(settings) {
  const style = settings?.style;
  if (style == null) return null;
  if (!STYLES.includes(style)) throw new InstallError('Unknown style: ' + style);
  return Buffer.from(style + '\n');
}

// null for an app from before there was a choice
function parseStyle(data) {
  const text = data == null ? '' : data.toString('latin1');
  return STYLES.find(style => text === style + '\n' || text === style) ?? null;
}

module.exports = { STYLE, STYLES, chosenPayload, chosenStyle, enginePayload, payloads, styleFolder, prepareStyle, parseStyle };
