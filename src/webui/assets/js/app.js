//
// app.js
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
// Entry point: wires the modules together and switches between views.
//
//   api.js        every /api/* call
//   util.js       DOM lookup, formatting, path helpers
//   machine.js    the running machine and what the web UI can do on it
//   dashboard.js  status polling, hardware / storage meters, reboot & reset
//   files.js      SD card file browser
//   screen-captures.js  the Screen Captures page (list, gallery, preview)
//   menu.js       pop-up menu for a file row's Actions button
//   editor.js     overlay editor for config files and BASIC listings
//   profiles.js   the Profiles page (profiles_data.js reads the files)
//   basic.js      C64 BASIC V2 tokeniser / detokeniser (listing <-> PRG)
//   snow.js       snow and a Santa hat from 19 to 31 December
//   ../update/    the Update page (release check, upload of bmc64-update.zip)
//

import { $ } from "./util.js";
import { initDashboard, refreshVolumes, startStatusPolling } from "./dashboard.js";
import { initFiles, loadDir, filesHash, pathFromHash } from "./files.js";
import { initScreenCaptures, showScreenCaptures, hideScreenCaptures } from "./screen-captures.js";
import { initEditor } from "./editor.js";
import { initProfiles, loadProfiles } from "./profiles.js";
import { loadMachine } from "./machine.js";
import { initSnow } from "./snow.js";
import { initUpdate, showUpdate } from "../update/update.js";
import { UPDATER } from "../update/settings.js";

// "#/screen-captures/C128" opens that machine's folder.
function machineFromHash() {
  const m = /^#\/screen-captures\/([^/]+)$/.exec(location.hash);
  return m ? decodeURIComponent(m[1]) : null;
}

function route() {
  const hash = location.hash || "#/dashboard";
  const view = hash.startsWith("#/files") ? "files"
             : hash.startsWith("#/screen-captures") ? "screen-captures"
             : hash.startsWith("#/profiles") ? "profiles"
             : hash.startsWith("#/update") && UPDATER.enabled ? "update" : "dashboard";
  $("view-dashboard").hidden = view !== "dashboard";
  $("view-files").hidden = view !== "files";
  $("view-screen-captures").hidden = view !== "screen-captures";
  if (view !== "screen-captures") hideScreenCaptures();
  $("view-profiles").hidden = view !== "profiles";
  $("view-update").hidden = view !== "update";
  $("fb-drop").hidden = view !== "files";

  document.querySelectorAll(".nav-item[data-view]").forEach((el) => {
    el.classList.toggle("active", el.dataset.view === view);
  });

  if (view === "files") {
    loadDir(pathFromHash());
  } else if (view === "screen-captures") {
    showScreenCaptures(machineFromHash());
  } else if (view === "profiles") {
    loadProfiles();
  } else if (view === "update") {
    showUpdate();
  } else {
    refreshVolumes();
  }
}

initDashboard();
initFiles();
initScreenCaptures();
initEditor();
initProfiles();
initSnow();
// The Update page is left out when updater.cfg turns it off.
if (UPDATER.enabled) {
  initUpdate($("view-update"));
} else {
  document.querySelector('.nav-item[data-view="update"]').remove();
}

$("qa-files").addEventListener("click", () => { location.hash = filesHash("/"); });
window.addEventListener("hashchange", route);

// The file actions depend on the machine, so know it before the first view.
await loadMachine();
route();
startStatusPolling();
