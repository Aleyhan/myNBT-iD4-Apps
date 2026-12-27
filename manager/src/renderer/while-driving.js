// SPDX-License-Identifier: GPL-3.0-only
// the option for cars whose iDrive locks added apps while driving; it is saved on the head unit, not per app
(function () {
  const field = document.getElementById('while-driving-field');
  const box = document.getElementById('while-driving');
  const note = document.getElementById('while-driving-note');
  // on: null until the head unit was read, and after an error that leaves it unknown
  const view = { generation: 0, on: null };

  // a result from before a disconnect is dropped
  view.clear = () => {
    view.generation += 1;
    view.on = null;
    note.textContent = '';
  };

  view.show = ({ connected, busy, consent }) => {
    field.hidden = !connected;
    box.checked = view.on === true;
    box.indeterminate = connected && view.on === null;
    box.disabled = busy || !consent || view.on === null;
  };

  async function ask(choice, done) {
    const { generation } = view;
    try {
      const on = await window.installer.whileDriving(choice);
      if (generation === view.generation) [view.on, note.textContent] = [on, done];
    } catch (error) {
      if (generation !== view.generation) return;
      view.on = null;
      note.textContent = error.message + ' Connect again to see what is saved.';
    }
  }

  view.read = () => ask(undefined, '');
  view.save = () => {
    const { checked } = box;
    note.textContent = 'Saving…';
    return ask({ on: checked }, 'Saved. Restart the NBT to apply it.');
  };

  window.whileDriving = view;
})();
