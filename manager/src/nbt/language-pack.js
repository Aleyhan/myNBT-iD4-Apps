// SPDX-License-Identifier: GPL-3.0-only
// an app in another language than English: a pack beside its files holds only what differs from them, and here the
// two become the files that go to the head unit
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { InstallError } = require('./errors');
const { entries, replaceEntries } = require('./zip-entries');

// in the app's folder: its language, then its phrases for the page; an English app has no such file
const LANGUAGE = 'language';
const ENGLISH = 'en';
// beside the apps' payloads: the languages of this build with their own names
const LANGUAGES = 'languages.json';
const NAME = /^[a-z]{2}$/;
const LIMIT = 32767, LONGEST = 200;
const places = text => text.split('#').length;

// a phrase in Latin-1 and its translation in UTF-8, with a place for the same numbers
function validLine(line) {
  const [phrase, said, ...rest] = line.split('\t');
  if (!phrase || !said || rest.length || said.length > LONGEST || places(phrase) !== places(said)) return false;
  try {
    return !/[\0-\x1f\u{10000}-\u{10ffff}]/u.test(new TextDecoder('utf-8', { fatal: true }).decode(Buffer.from(said, 'latin1')));
  } catch {
    return false;
  }
}

// the page takes a damaged file for none, so a mistake is refused before it gets there
function checkWords(words, language) {
  const [first, ...lines] = words.toString('latin1').split('\n');
  if (words.length > LIMIT || words.includes(0) || first !== language || lines.pop() !== '' || !lines.every(validLine)) {
    throw new InstallError('The words of language ' + language + ' are damaged.');
  }
}

// the same members with the same text numbers as the English archive
function checkTexts(english, other, language) {
  const numbers = text => text.toString('utf8').split('\n').map(line => /^(\d+)=./.exec(line)?.[1]).join();
  const [own, said] = [entries(english), entries(other)];
  if (own.size !== said.size || [...own].some(([name, text]) => !said.has(name) || numbers(text) !== numbers(said.get(name)) ||
      text.toString('utf8').split('\n')[0] !== said.get(name).toString('utf8').split('\n')[0])) {
    throw new InstallError('The menu texts of language ' + language + ' are damaged.');
  }
}

// what the page shows for one of its English phrases
function translated(words, phrase) {
  const line = words?.toString('latin1').split('\n').find(text => text.startsWith(phrase + '\t'));
  return line ? Buffer.from(line.slice(phrase.length + 1), 'latin1').toString('utf8') : phrase;
}

// pack: the checked English files of a look; folder: where they come from
async function localize(pack, folder, language = ENGLISH) {
  if (language === ENGLISH) return pack;
  if (!NAME.test(language)) throw new InstallError('Unknown language: ' + language);
  const source = join(folder, 'languages', language);
  const names = await fs.readdir(source).catch(() => {
    throw new InstallError('This app does not have the language ' + language + '.');
  });
  const files = { ...pack.files };
  const texts = Object.keys(files).find(name => name.endsWith('_ALL_Texts.zip'));
  let words = null;
  for (const name of names) {
    const data = await fs.readFile(join(source, name));
    if (name === LANGUAGE) words = data;
    else if (/_ALL_Images\.zip$/.test(name) && files[name]) files[name] = replaceEntries(files[name], data);
    else if (/(\.xml|_ALL_Texts\.zip)$/.test(name) && files[name]) files[name] = data;
    else throw new InstallError('Unexpected file in the language ' + language + ': ' + name);
  }
  if (!words || !names.includes(texts)) throw new InstallError('The language ' + language + ' is not complete.');
  checkWords(words, language);
  checkTexts(pack.files[texts], files[texts], language);
  return { ...pack, files, words };
}

// a build without packs has English only
async function languageList(payload) {
  const text = await fs.readFile(join(payload, LANGUAGES), 'utf8').catch(() => '[]');
  const list = JSON.parse(text);
  if (!Array.isArray(list) || !list.every(({ id, name }) => NAME.test(id) && typeof name === 'string' && name)) {
    throw new InstallError('The list of languages is damaged.');
  }
  return [{ id: ENGLISH, name: 'English' }, ...list.map(({ id, name }) => ({ id, name }))];
}

function parseLanguage(data) {
  const first = data?.toString('latin1').split('\n')[0] ?? '';
  return NAME.test(first) ? first : ENGLISH;
}

module.exports = { ENGLISH, LANGUAGE, LANGUAGES, LIMIT, languageList, localize, parseLanguage, translated };
