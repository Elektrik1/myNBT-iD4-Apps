// SPDX-License-Identifier: GPL-3.0-only
// what the page tells the phone's system before a request goes to Node
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

function page(platform, refuse) {
  const calls = [];
  const Capacitor = {
    getPlatform: () => platform, addListener: () => {},
    nativePromise: async (plugin, name, args) => {
      if (name === 'isReady') return { ready: true };
      calls.push(name === 'useAdapter' ? 'use ' + args.address : name);
      if (name === refuse) throw new Error('no');
      return {};
    },
  };
  const context = vm.createContext({ Capacitor });
  context.window = context;
  vm.runInContext(readFileSync(join(__dirname, '../www/transport-phone.js'), 'utf8'), context);
  return { calls, send: args => context.phoneTransport.send({ kind: 'request', id: 1, args }) };
}

test('Android gets the chosen adapter before Node uses it, and none for Automatic', async () => {
  const { calls, send } = page('android');
  await send({ localAddress: '169.254.10.20' });
  await send({ localAddress: undefined });
  await send({ operation: 'status' });
  assert.deepEqual(calls, ['use 169.254.10.20', 'send', 'use ', 'send', 'send']);
});

test('a refused adapter does not hold the request back', async () => {
  const { calls, send } = page('android', 'useAdapter');
  await send({ localAddress: '169.254.10.20' });
  assert.deepEqual(calls, ['use 169.254.10.20', 'send']);
});

test('an iPhone is not asked', async () => {
  const { calls, send } = page('ios');
  await send({ localAddress: '169.254.10.20' });
  assert.deepEqual(calls, ['send']);
});
