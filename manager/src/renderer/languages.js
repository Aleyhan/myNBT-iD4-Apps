// SPDX-License-Identifier: GPL-3.0-only
// the language an app is installed in; the first choice for an app that is not installed is the last one made
(function () {
  const byId = id => document.getElementById(id);
  const ENGLISH = 'en', LAST = 'language';
  let list = [];
  // a choice stays until that language is on the head unit, also through Connect
  const choices = new Map();

  function last() {
    const id = localStorage.getItem(LAST);
    return list.some(language => language.id === id) ? id : ENGLISH;
  }

  // Android Auto and CarPlay bring their own languages
  const offered = app => list.length > 1 && !app.releases;
  const onUnit = state => state?.installed && !state.error ? state.language ?? ENGLISH : undefined;

  function chosen(app, state) {
    return offered(app) ? choices.get(app.id) ?? onUnit(state) ?? last() : ENGLISH;
  }

  function differs(app, state) {
    const now = onUnit(state);
    return offered(app) && now !== undefined && chosen(app, state) !== now;
  }

  const nameOf = id => list.find(language => language.id === id)?.name ?? id;

  function show(app, state, { busy, choose }) {
    const box = byId('languages'), select = byId('language');
    box.hidden = !offered(app);
    if (box.hidden) return;
    select.value = chosen(app, state);
    select.disabled = busy;
    select.onchange = () => {
      choices.set(app.id, select.value);
      localStorage.setItem(LAST, select.value);
      choose();
    };
    byId('language-note').textContent = differs(app, state) ?
      'The NBT has ' + nameOf(onUnit(state)) + '. Press Change language to install the app in ' +
        nameOf(select.value) + '.' :
      'The words of this app on the NBT. To change them later, install the app again.';
  }

  function fill(languages = []) {
    list = languages;
    byId('language').replaceChildren(...list.map(({ id, name }) => new Option(name, id)));
  }

  // an install that fails leaves no word about the language, so it is kept until one succeeds
  const attempt = (app, id) => offered(app) && choices.set(app.id, id);

  window.languages = { attempt, chosen, differs, fill, installed: app => choices.delete(app.id), show };
})();
