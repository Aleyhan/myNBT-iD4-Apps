// SPDX-License-Identifier: GPL-3.0-only
// the options that count for all pages; they are saved on the head unit, not per app
(function () {
  // on: null until the head unit was read, and after an error that leaves it unknown
  const views = ['while-driving', 'come-back'].map(id => ({ id, on: null, field: document.getElementById(id + '-field'),
    box: document.getElementById(id), note: document.getElementById(id + '-note') }));
  let generation = 0;

  async function ask(view, on, done) {
    const asked = generation;
    try {
      const saved = await window.installer.option({ id: view.id, on });
      if (asked === generation) [view.on, view.note.textContent] = [saved, done];
    } catch (error) {
      if (asked !== generation) return;
      view.on = null;
      view.note.textContent = error.message + ' Connect again.';
    }
  }

  window.headUnitOptions = {
    // a result from before a disconnect is dropped
    clear() {
      generation += 1;
      for (const view of views) [view.on, view.note.textContent] = [null, ''];
    },

    show({ connected, busy, consent }) {
      for (const { on, field, box } of views) {
        field.hidden = !connected;
        box.checked = on === true;
        box.indeterminate = connected && on === null;
        box.disabled = busy || !consent || on === null;
      }
    },

    async read() {
      for (const view of views) await ask(view, undefined, '');
    },

    onChange(save) {
      for (const view of views) view.box.addEventListener('change', () => save(() => {
        const { checked } = view.box;
        view.note.textContent = 'Saving…';
        return ask(view, checked, 'Saved. Update your apps, then restart the NBT.');
      }));
    },
  };
})();
