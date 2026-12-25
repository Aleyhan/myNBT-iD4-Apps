// SPDX-License-Identifier: GPL-3.0-only
// an app in another language: the pack over the English files, what the head unit gets, status and updates
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { languageList, localize, parseLanguage, translated } = require('#nbt/language-pack');
const { InstallError } = require('#nbt/errors');
const { checkPageUpdate } = require('#nbt/page-update');
const { entries, replaceEntries } = require('#nbt/zip-entries');
const { BoostAndTorqueNbt } = require('#boost/remote');
const { DIRECTORY } = require('#boost/paths');
const app = require('#boost/descriptor');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { fakePayload } = require('#tools/fake-payload');
const { zip } = require('#tools/fake-sport');

const PICTURE = Buffer.from('89504e470d0a1a0a706f6c736b69', 'hex');
const IMAGES = 'BoostAndTorque_ALL_Images.zip', TEXTS = 'BoostAndTorque_ALL_Texts.zip';
const WORDS = Buffer.from('pl\nBoost\tDoładowanie\n¼ mile\t¼ mili\n');
const quiet = () => {};

async function setup(t) {
  const root = await fs.mkdtemp(join(__dirname, 'language-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const folder = join(root, 'payload'), pack = join(folder, 'languages', 'pl');
  await fakePayload(folder);
  await fs.mkdir(pack, { recursive: true });
  await fs.writeFile(join(pack, 'language'), WORDS);
  await fs.writeFile(join(pack, IMAGES), zip({ '55001.png': PICTURE }));
  await fs.writeFile(join(pack, TEXTS), zip({ 'de.txt': '100000=de\n1=Doładowanie\n' }));
  const fake = new FakeHeadUnit(join(root, 'car'));
  await fake.seed();
  return { folder, pack, fake, nbt: new BoostAndTorqueNbt(fake), english: await app.loadPayload(folder, true) };
}

test('a pack replaces only the images it has, and the same two archives give the same bytes', () => {
  const own = zip({ '1.png': 'one', '2.png': 'two', '3.png': 'three' });
  const merged = replaceEntries(own, zip({ '2.png': 'a longer second one' }));
  const files = entries(merged);
  assert.deepEqual([...files.keys()], ['1.png', '2.png', '3.png']);
  assert.deepEqual([...files.values()].map(String), ['one', 'a longer second one', 'three']);
  assert.deepEqual(replaceEntries(own, zip({ '2.png': 'a longer second one' })), merged);
  assert.deepEqual(entries(replaceEntries(own, own)), entries(own));
  assert.throws(() => replaceEntries(own, zip({ '4.png': 'four' })), /no entry 4\.png/);
});

test('an app is installed, recognized and updated in its language', async t => {
  const { folder, pack, fake, nbt, english } = await setup(t);
  assert.equal(await localize(english, folder, 'en'), english);
  const polish = await localize(english, folder, 'pl');
  assert.equal(translated(polish.words, 'Boost'), 'Doładowanie');
  assert.equal(translated(undefined, 'Boost'), 'Boost');
  assert.deepEqual(entries(polish.files[IMAGES], 900000).get('55001.png'), PICTURE);

  await app.install(nbt, polish.providers, polish.files, quiet, undefined, { words: polish.words });
  assert.deepEqual(await fs.readFile(fake.path(DIRECTORY + '/language')), WORDS);
  assert.equal((await app.status(nbt, quiet)).language, 'pl');
  assert.deepEqual(await checkPageUpdate(nbt, polish), { current: true });
  assert.deepEqual(await checkPageUpdate(nbt, english), { current: false });
  await fs.writeFile(join(pack, 'language'), 'pl\nBoost\tDoładowanie\nTorque\tMoment\n');
  assert.deepEqual(await checkPageUpdate(nbt, await localize(english, folder, 'pl')), { current: false });

  await app.install(nbt, english.providers, english.files, quiet);
  assert.equal((await app.status(nbt, quiet)).language, 'en');
  assert.deepEqual(await checkPageUpdate(nbt, english), { current: true });
  await app.uninstall(nbt, quiet);
  await assert.rejects(fs.stat(fake.path(DIRECTORY)), { code: 'ENOENT' });
});

test('an unknown language, a stray file or damaged words change nothing', async t => {
  const { folder, pack, fake, english } = await setup(t);
  await assert.rejects(localize(english, folder, 'de'), /does not have the language de/);
  await assert.rejects(localize(english, folder, '../x'), /Unknown language/);
  for (const words of ['', 'de\nBoost\tA\n', 'pl\nBoost\n', 'pl\nBoost\tA', 'pl\nBoost\tA\tB\n', 'pl\nBoost\tA\0\n', 'pl\nBoost\t\n',
    'pl\nMap #\tMapa\n', 'pl\nMap #\t' + ' '.repeat(210) + '#\n', 'pl\nBo\0ost\tA\n', 'pl\nBoost\t😀\n', Buffer.from('pl\nBoost\t\xc5\n', 'latin1')]) {
    await fs.writeFile(join(pack, 'language'), words);
    await assert.rejects(localize(english, folder, 'pl'), /damaged/, JSON.stringify(words));
  }
  await fs.writeFile(join(pack, 'language'), WORDS);
  await fs.writeFile(join(pack, 'nbt_boost'), 'program');
  await assert.rejects(localize(english, folder, 'pl'), /Unexpected file/);
  await fs.rm(join(pack, 'nbt_boost'));
  for (const texts of [zip({ 'de.txt': '100000=de\n' }), zip({ 'de.txt': '100000=pl\n1=A\n' }), zip({ 'pl.txt': '100000=de\n1=A\n' }),
    zip({ 'de.txt': '100000=de\n1=\n' }), zip({ 'de.txt': '100000=de\n1?\n' }),
    zip({ 'de.txt': '100000=de\n1=A\n' }).subarray(0, 60), Buffer.alloc(0)]) {
    await fs.writeFile(join(pack, TEXTS), texts);
    await assert.rejects(localize(english, folder, 'pl'));
  }
  await fs.rm(join(pack, TEXTS));
  await assert.rejects(localize(english, folder, 'pl'), /not complete/);
  assert.equal(fake.sent.length, 0);
});

test('the list of languages starts with English, and a file of another kind reads as English', async t => {
  const { folder } = await setup(t);
  assert.deepEqual(await languageList(folder), [{ id: 'en', name: 'English' }]);
  await fs.writeFile(join(folder, 'languages.json'), '[{"id":"pl","name":"Polski"}]');
  assert.deepEqual((await languageList(folder)).map(({ id }) => id), ['en', 'pl']);
  await fs.writeFile(join(folder, 'languages.json'), '[{"id":"../x","name":"X"}]');
  await assert.rejects(languageList(folder), /damaged/);
  assert.equal(parseLanguage(Buffer.from('uk\nBoost\tНаддув\n')), 'uk');
  assert.equal(parseLanguage(Buffer.from('<html>')), 'en');
  assert.equal(parseLanguage(null), 'en');
});

test('a language file that is too large reads as English and is not read to its end', async t => {
  const { fake, nbt, english } = await setup(t);
  await app.install(nbt, english.providers, english.files, quiet);
  await fs.writeFile(fake.path(DIRECTORY + '/language'), Buffer.concat([Buffer.from('pl\n'), Buffer.alloc(40000, 'a')]));
  let asked;
  const execute = fake.execute.bind(fake);
  fake.execute = async (command, options) => {
    if (command !== "cat '" + DIRECTORY + "/language'") return execute(command, options);
    asked = options;
    throw new InstallError('SSH response exceeded the size limit.');
  };
  assert.equal((await app.status(nbt, quiet)).language, 'en');
  assert.deepEqual([asked.maxOutput, asked.strictLimit], [32767, true]);
});
