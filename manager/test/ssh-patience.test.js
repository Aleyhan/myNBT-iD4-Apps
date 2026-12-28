// SPDX-License-Identifier: GPL-3.0-only
// how long the Manager waits for a head unit that is slow, silent or not there
const assert = require('node:assert/strict');
const { once } = require('node:events');
const net = require('node:net');
const { test } = require('node:test');
const { Server, utils } = require('ssh2');
const { connect } = require('#nbt/ssh');

const login = (port, limits, logs = []) =>
  connect({ host: '127.0.0.1', port, password: 'local-test-only' }, text => logs.push(text), undefined, limits);

async function listening(t, server) {
  const sockets = new Set();
  server.on('connection', socket => sockets.add(socket));
  server.listen(0, '127.0.0.1');
  await once(server, 'listening');
  t.after(() => { for (const socket of sockets) socket.destroy?.(); server.close(); });
  return server.address().port;
}

test('a login that takes longer than the first wait still succeeds and says so in the log', async t => {
  let pair;
  do pair = utils.generateKeyPairSync('ed25519'); while (utils.parseKey(pair.private) instanceof Error);
  const server = new Server({ hostKeys: [pair.private] }, peer => {
    peer.on('error', () => {});
    peer.on('authentication', request => setTimeout(() => request.accept(), 400));
  });
  const logs = [];
  const session = await login(await listening(t, server), { answerMs: 150, loginMs: 5000 }, logs);
  session.close();
  assert.match(logs[0], /slow to answer the login/);
  assert.match(logs[1], /^SSH root@127\.0\.0\.1/);
});

test('a unit that takes the connection and then says nothing is named as slow, with the step it reached', async t => {
  const port = await listening(t, net.createServer(() => {}));
  await assert.rejects(login(port, { answerMs: 50, loginMs: 300 }), {
    message: 'SSH login not finished after 0 s (last step: connected).' });
});

test('a closed port is reported at once as no connection', async t => {
  const server = net.createServer();
  const port = await listening(t, server);
  await new Promise(resolve => server.close(resolve));
  await assert.rejects(login(port, { answerMs: 5000, loginMs: 5000 }), /^Error: No connection to 127\.0\.0\.1/);
});
