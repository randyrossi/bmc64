//
// popup-dialog.js
//
// BMC64 - A bare metal Commodore emulator for Raspberry Pi
// Copyright (C) 2026 aminch <https://github.com/aminch>
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.
//
// The web UI's pop-up: every question, choice and name it asks for, in
// place of the browser's confirm() and prompt(). One modal <dialog>,
// made on first use, as the screen capture preview (screen-captures.js);
// styled by .popup in style.css.
//

let dialog = null;
let titleEl, textEl, field, fieldName, input, actions;
let pending = null; // resolves the open pop-up

// Closes the pop-up and answers it with `value` (null for Cancel or Esc).
function finish(value) {
  const resolve = pending;
  pending = null;
  if (dialog.open) dialog.close();
  if (resolve) resolve({ value, text: input.value });
}

function ensureDialog() {
  if (dialog) return;
  dialog = document.createElement("dialog");
  dialog.className = "card popup";
  dialog.setAttribute("aria-labelledby", "popup-title");

  titleEl = document.createElement("h2");
  titleEl.id = "popup-title";
  textEl = document.createElement("div");
  textEl.className = "popup-text";

  field = document.createElement("label");
  field.className = "popup-field";
  fieldName = document.createElement("span");
  input = document.createElement("input");
  input.type = "text";
  input.autocomplete = "off";
  input.spellcheck = false;
  field.append(fieldName, input);

  actions = document.createElement("div");
  actions.className = "popup-actions";
  dialog.append(titleEl, textEl, field, actions);

  // Esc is Cancel.
  dialog.addEventListener("cancel", (ev) => {
    ev.preventDefault();
    finish(null);
  });
  // Return in the text box is the main button.
  input.addEventListener("keydown", (ev) => {
    if (ev.key !== "Enter") return;
    ev.preventDefault();
    const main = actions.querySelector(".btn-primary, .btn-danger");
    if (main) main.click();
  });
  document.body.appendChild(dialog);
}

// Opens the pop-up:
//   title    the question, in the heading
//   text     more about it; a blank line starts a new paragraph, a line
//            break a new line
//   input    { label, value }: a text box, for a name
//   buttons  [{ label, value, primary, danger }], left to right; one
//            without a value is Cancel. `primary` (blue) or `danger` (red)
//            marks the main one, which Return in the text box presses.
// Resolves with { value, text }: the button's value, or null for Cancel or
// Esc, and the text box's text.
export function popup({ title, text = "", input: box = null, buttons }) {
  ensureDialog();
  if (pending) finish(null);

  titleEl.textContent = title;
  textEl.replaceChildren(...text.split("\n\n").filter(Boolean).map((part) => {
    const p = document.createElement("p");
    p.textContent = part;
    return p;
  }));
  textEl.hidden = !text;
  field.hidden = !box;
  fieldName.textContent = box ? box.label || "" : "";
  input.value = box ? box.value || "" : "";

  actions.replaceChildren(...buttons.map((b) => {
    const el = document.createElement("button");
    el.type = "button";
    el.className = "btn" + (b.danger ? " btn-danger" : b.primary ? " btn-primary" : "");
    el.textContent = b.label;
    el.addEventListener("click", () => finish(b.value === undefined ? null : b.value));
    return el;
  }));

  return new Promise((resolve) => {
    pending = resolve;
    dialog.showModal();
    if (box) {
      input.focus();
      input.select();
    } else {
      (actions.querySelector(".btn-primary, .btn-danger") || actions.lastElementChild).focus();
    }
  });
}

// A yes or no question: Cancel and `ok`. TRUE if `ok` was chosen.
export async function popupConfirm({ title, text = "", ok = "OK", cancel = "Cancel", danger = false }) {
  const { value } = await popup({
    title, text,
    buttons: [{ label: cancel }, { label: ok, value: "ok", primary: !danger, danger }],
  });
  return value === "ok";
}

// Asks for a name: the text, trimmed, or null for Cancel.
export async function popupAsk({ title, text = "", label = "", value = "", ok = "OK" }) {
  const answer = await popup({
    title, text, input: { label, value },
    buttons: [{ label: "Cancel" }, { label: ok, value: "ok", primary: true }],
  });
  return answer.value === "ok" ? answer.text.trim() : null;
}
