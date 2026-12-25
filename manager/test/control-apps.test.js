// SPDX-License-Identifier: GPL-3.0-only
// offline checks of the app that asks the engine unit for something: MHD
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { basename, join } = require('node:path');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const { helper, logger, zip } = require('#tools/fake-sport');

const root = join(__dirname, '../..');
const quiet = () => {};
const apps = [
  { id: 'mhd', title: 'MHD', program: 'nbt_mhd', etch: 229 },
];

async function setup(t, { id, title, program }) {
  const folder = await fs.mkdtemp(join(tmpdir(), id + '-'));
  t.after(() => fs.rm(folder, { force: true, recursive: true }));
  const installer = join(root, 'apps', id, 'installer');
  const [app, paths, { stage }] = ['descriptor', 'paths', 'stage'].map(name => require(join(installer, name)));
  const name = basename(paths.DIRECTORY);
  const unit = new FakeHeadUnit(join(folder, 'unit'));
  await unit.seed();
  const xml = `<pluginApps><pluginApp text="${title}"><imageIdModel id="200" imageId="55000"/>` +
    '<imageIdModel id="201" imageId="55004"/></pluginApp></pluginApps>';
  const images = {};
  for (let image = 55000; image <= 55004; ++image) images[image + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  const write = (file, data) => fs.writeFile(join(folder, file), data);
  await fs.copyFile(join(root, 'apps', id, 'page', paths.MANIFEST), join(folder, paths.MANIFEST));
  await write(name + '.xml', xml);
  await write(name + '_ALL_Texts.zip', zip({ 'de.txt': `100000=de\n1=${title}\n2=${title}\n` }));
  await write(name + '_ALL_Images.zip', zip(images));
  await write('nbt_sport', helper(id));
  await write('nbt_log', logger());
  await write(program, helper('', `/fs/ram3/${id}-outcome\0`));
  await write(paths.LIBRARY, Buffer.concat([elf(['pluginAppInfo'], ['app_export', 'core_export']),
    Buffer.from(`${name}\0${id}-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0`)]));
  await write('symbols.txt', 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n');
  await stage(folder, join(folder, 'staged'));
  const { providers, files } = await app.loadPayload(join(folder, 'staged'), true);
  const remote = app.remote(unit);
  return { app, paths, name, unit, remote, files, folder, install: () => app.install(remote, providers, files, quiet) };
}

for (const entry of apps) {
  test(entry.title + ' is an app of its own with a packaged preview', () => {
    const found = discoverApps(root).get(entry.id);
    assert.equal(found.name, entry.title);
    const { image } = require(join(root, 'apps', entry.id, 'app.json'));
    assert.ok(require(join(root, 'package.json')).build.files.includes(image));
    for (const other of apps) {
      const manifest = require('node:fs').readFileSync(join(root, 'apps', other.id, 'page',
        require(join(root, 'apps', other.id, 'installer/paths')).MANIFEST), 'utf8');
      assert.ok(manifest.includes(`<id>${other.etch}</id>`));
    }
  });

  test(entry.title + ' installs and removes only its own files and sends nothing to the engine', async t => {
    const { app, paths, unit, remote, files, install } = await setup(t, entry);
    assert.equal(app.fileCount, 8);
    assert.equal(app.settingsFields, undefined);
    await install();
    const directory = unit.path(paths.DIRECTORY);
    assert.deepEqual((await fs.readdir(directory)).sort(), [...paths.PAYLOAD, 'armed'].sort());
    assert.ok(unit.sent.some(command => command.startsWith(`chmod 0755 '${paths.DIRECTORY}/${entry.program}.tmp'`)));
    assert.ok(unit.sent.every(command => !new RegExp(entry.program + "'? ").test(command)));
    for (const name of paths.PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
    await app.uninstall(remote, quiet);
    await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
  });

  test(entry.title + ' refuses the files of another app and names its own logs', async t => {
    const { app, paths, unit, remote, files, folder, install } = await setup(t, entry);
    const own = files[entry.program];
    files[entry.program] = helper('', '/fs/ram3/xdrive-outcome\0');
    await assert.rejects(install(), /wrong helper/);
    files[entry.program] = own;
    files[paths.MANIFEST] = Buffer.from(files[paths.MANIFEST].toString().replace(`<id>${entry.etch}</id>`, '<id>227</id>'));
    await assert.rejects(install(), /is not/);
    assert.deepEqual(unit.sent, []);
    const header = await fs.readFile(join(root, 'apps', entry.id, 'ram_files.h'), 'utf8');
    assert.ok(header.includes('"/fs/ram3/boost-and-torque-reader.lock"'));
    for (const path of [paths.LOGS.LOG, paths.LOGS.READER]) {
      assert.ok(header.includes('"' + path + '"'));
      await fs.writeFile(unit.path(path), path);
      await app.saveLogs(remote, folder, quiet);
      assert.equal(await fs.readFile(join(folder, basename(path)), 'utf8'), path);
    }
  });
}
