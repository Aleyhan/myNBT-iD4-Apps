// SPDX-License-Identifier: GPL-3.0-only
// the language an app is installed in: the last one chosen, whichever app it was chosen for
(function () {
  const byId = id => document.getElementById(id);
  const ENGLISH = 'en', LAST = 'language';
  let list = [];

  function last() {
    const id = localStorage.getItem(LAST);
    return list.some(language => language.id === id) ? id : undefined;
  }

  // Android Auto and CarPlay bring their own languages
  const offered = app => list.length > 1 && !app.releases;
  const onUnit = state => state?.installed && !state.error ? state.language ?? ENGLISH : undefined;

  // after an error the state still names the language the app had or was to get
  function chosen(app, state) {
    return offered(app) ? last() ?? state?.language ?? ENGLISH : ENGLISH;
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
      localStorage.setItem(LAST, select.value);
      choose();
    };
    byId('language-state').textContent = differs(app, state) ? 'On the NBT: ' + nameOf(onUnit(state)) : '';
  }

  function fill(languages = []) {
    list = languages;
    byId('language').replaceChildren(...list.map(({ id, name }) => new Option(name, id)));
  }

  window.languages = { chosen, differs, fill, show };
})();
