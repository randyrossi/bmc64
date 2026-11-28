//
// files.js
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
// Files view: browse the SD card, upload, download, rename, delete, create
// folders, autostart, attach disk images to a drive, and open the
// config-file and BASIC editors. Each row has one
// "Actions" button that opens a menu of what applies to that entry;
// clicking the name does the most common one (open a folder, run, edit).
//

import { $, fmtBytes, normPath, parentPath } from "./util.js";
import * as api from "./api.js";
import { openEditor, openBasicEditor } from "./editor.js";
import { LOAD_ADDRESS, parsePrg } from "./basic.js";
import { toggleMenu } from "./menu.js";
import { canRun, hasBasicEditor } from "./machine.js";

// The SD card's volume; the USB sticks are "USB", "USB2" and "USB3".
const SD_VOL = "SD";

// current location (set by loadDir)
let fbVol = SD_VOL;
let fbPath = "/";
let fbNames = new Set(); // file names in the current folder (for overwrite checks)

const FILE_ICONS = {
  d64: "▣", d71: "▣", d81: "▣", d82: "▣", g64: "▣", t64: "▣", tap: "▤",
  prg: "▶", crt: "▦", sid: "♪", txt: "≣", nfo: "≣", zip: "▤",
};

const extOf = (name) => (name.split(".").pop() || "").toLowerCase();

// Types this machine's Autostart accepts (the device says which).
function isRunnable(name) {
  return canRun(extOf(name));
}

// Disk images that can be attached to a drive; the emulator has the final
// say, and the drive stays empty if it can't use the file.
const DISK_TYPES = new Set(["d64", "d71", "d80", "d81", "d82", "g64", "x64"]);
const isDiskImage = (name) => DISK_TYPES.has(extOf(name));

// Disks, tapes and programs are autostarted, like the menu's Autostart item;
// a cartridge image is attached (which resets the machine).
const runVerb = (name) =>
  extOf(name) === "crt" ? "Attach cartridge" : "Autostart";

function fileIcon(name, isDir) {
  if (isDir) return "▸";
  const ext = (name.split(".").pop() || "").toLowerCase();
  return FILE_ICONS[ext] || "•";
}

// "#/files/games" on the SD card, "#/files/USB:/games" on a stick (FAT
// names have no ':').
export function filesHash(path, vol = SD_VOL) {
  path = normPath(path);
  const drive = vol === SD_VOL ? "" : "/" + encodeURIComponent(vol) + ":";
  if (path === "/") return "#/files" + (drive ? drive + "/" : "");
  return "#/files" + drive + path.split("/").map(encodeURIComponent).join("/");
}

// The volume and path in the address.
function locationFromHash() {
  const raw = (location.hash || "").slice("#/files".length);
  try {
    const parts = raw.split("/").map(decodeURIComponent);
    if (parts.length > 1 && parts[1].endsWith(":")) {
      return { vol: parts[1].slice(0, -1), path: normPath(parts.slice(2).join("/")) };
    }
    return { vol: SD_VOL, path: normPath(parts.join("/")) };
  } catch (e) {
    return { vol: SD_VOL, path: "/" };
  }
}

export const pathFromHash = () => locationFromHash().path;
export const volFromHash = () => locationFromHash().vol;

function renderCrumbs(vol, path) {
  const box = $("fb-crumbs");
  box.textContent = "";
  const root = document.createElement("a");
  root.href = filesHash("/", vol);
  root.textContent = vol;
  box.appendChild(root);

  const parts = normPath(path).split("/").filter(Boolean);
  let acc = "";
  parts.forEach((seg, i) => {
    acc += "/" + seg;
    const sep = document.createElement("span");
    sep.className = "sep";
    sep.textContent = "/";
    box.appendChild(sep);
    if (i === parts.length - 1) {
      const cur = document.createElement("span");
      cur.className = "cur";
      cur.textContent = seg;
      box.appendChild(cur);
    } else {
      const a = document.createElement("a");
      a.href = filesHash(acc, vol);
      a.textContent = seg;
      box.appendChild(a);
    }
  });
}

// A file name that acts as a link running `action` when clicked.
function nameLink(name, title, action) {
  const a = document.createElement("a");
  a.href = "#";
  a.title = title;
  a.textContent = name;
  a.addEventListener("click", (ev) => {
    ev.preventDefault();
    action();
  });
  return a;
}

// The entries of a row's Actions menu; empty when nothing applies (the
// device marks its own config files and /firmware as protected).
function rowActions(e, path) {
  const items = [];
  if (!e.dir && isRunnable(e.name)) {
    items.push({ label: runVerb(e.name), run: () => runFile(path, e.name) });
  }
  if (!e.dir && isDiskImage(e.name)) {
    items.push({ label: "Attach to drive 8", run: () => attachFile(path, e.name, 8) });
    items.push({ label: "Attach to drive…", run: () => attachFile(path, e.name) });
  }
  if (!e.dir && e.edit) {
    items.push({ label: "Edit…", run: () => editFile(path, e.name) });
  }
  // Whether a .prg is BASIC can only be told by reading it, which is left to
  // the click rather than done for every file in a folder listing.
  if (!e.dir && extOf(e.name) === "prg" && hasBasicEditor()) {
    items.push({ label: "Edit listing…", run: () => editListing(path, e) });
  }
  if (!e.dir) {
    items.push({ label: "Download", href: api.downloadUrl(fbVol, path) });
  }
  if (!e.protected) {
    items.push({ label: "Rename…", run: () => renameEntry(path, e.name) });
    items.push({ label: "Delete", danger: true,
                 run: () => deleteEntry(path, e.name, e.dir) });
  }
  return items;
}

function actionsButton(e, path) {
  const items = rowActions(e, path);
  if (!items.length) return null;
  const b = document.createElement("button");
  b.className = "btn act-btn";
  b.textContent = "Actions ▾";
  b.title = "Actions for " + e.name;
  b.setAttribute("aria-haspopup", "menu");
  b.setAttribute("aria-expanded", "false");
  b.addEventListener("click", () => toggleMenu(b, items));
  return b;
}

// "YYYY-MM-DDTHH:MM:SS" -> "YYYY-MM-DD HH:MM" (the phone layout has no
// room for the seconds).
const shortTime = (mtime) => mtime.slice(0, 16).replace("T", " ");

// ---- sorting ----

// Each column's first direction: names A–Z, sizes and dates largest and
// newest first (so new uploads come to the top).
const SORT_FIRST_DIR = { name: 1, size: -1, mtime: -1 };
const SORT_STORE = "bmc64.files.sort";

// Remembered in this browser only; any problem with storage just means
// sorting by name.
function loadSort() {
  try {
    const s = JSON.parse(localStorage.getItem(SORT_STORE));
    if (s && SORT_FIRST_DIR[s.key] && (s.dir === 1 || s.dir === -1)) return s;
  } catch (e) {
    /* no storage */
  }
  return { key: "name", dir: 1 };
}

let fbSort = loadSort();

function setSort(key, dir) {
  fbSort = { key, dir };
  try {
    localStorage.setItem(SORT_STORE, JSON.stringify(fbSort));
  } catch (e) {
    /* no storage */
  }
  showSort();
  if (fbListing) renderListing();
}

// A header click sorts by that column, or turns the order round if it
// already does.
function sortBy(key) {
  setSort(key, fbSort.key === key ? -fbSort.dir : SORT_FIRST_DIR[key]);
}

function showSort() {
  for (const b of document.querySelectorAll(".fb-sort-h")) {
    const on = b.dataset.sort === fbSort.key;
    b.parentElement.setAttribute("aria-sort",
      on ? (fbSort.dir === 1 ? "ascending" : "descending") : "none");
    b.dataset.arrow = on ? (fbSort.dir === 1 ? "▲" : "▼") : "";
  }
  $("fb-sort").value = fbSort.key + ":" + fbSort.dir;
}

// Folders stay above files; within each, by the chosen column, then by name.
function compareEntries(a, b) {
  if (!!a.dir !== !!b.dir) return a.dir ? -1 : 1;
  const byName = a.name.toLowerCase().localeCompare(b.name.toLowerCase());
  let order = 0;
  if (fbSort.key === "size") {
    order = (a.size || 0) - (b.size || 0);
  } else if (fbSort.key === "mtime") {
    // "YYYY-MM-DDTHH:MM:SS" sorts as text; an unknown date as the oldest.
    const x = a.mtime || "";
    const y = b.mtime || "";
    order = x < y ? -1 : x > y ? 1 : 0;
  } else {
    order = byName;
  }
  return order * fbSort.dir || byName;
}

// The folder last listed, kept so a new sort order needs no new listing.
let fbListing = null;

// ---- drives ----

// The drives the device had when the page was loaded (or Refresh pressed).
let fbDrives = [];

async function loadDrives() {
  try {
    fbDrives = (await api.getVolumes()).volumes || [];
  } catch (e) {
    fbDrives = [];
  }
  renderDrives();
}

// The drives under Files in the sidebar, while there is more than one; the
// one shown is highlighted while the Files page is open.
function renderDrives() {
  const box = $("nav-drives");
  const onFiles = (location.hash || "").startsWith("#/files");
  box.textContent = "";
  box.hidden = fbDrives.length < 2;
  for (const d of fbDrives) {
    const a = document.createElement("a");
    a.className = "nav-item nav-drive" + (onFiles && d.id === fbVol ? " on" : "");
    a.href = filesHash("/", d.id);
    a.textContent = d.kind === "sdcard" ? "SD card" : d.id;
    box.appendChild(a);
  }
}

// `vol` defaults to the one in the address, which is the one shown.
export async function loadDir(path, vol = volFromHash()) {
  path = normPath(path);
  fbVol = vol;
  renderDrives();
  $("fb-up").disabled = path === "/";
  $("fb-newbasic").hidden = !hasBasicEditor();
  $("fb-status").className = "msg";
  $("fb-status").textContent = "Loading…";
  $("fb-rows").textContent = "";
  fbListing = null;

  let data;
  try {
    data = await api.listDir(vol, path);
  } catch (e) {
    $("fb-status").className = "msg err";
    $("fb-status").textContent = e.status === 404 && vol !== SD_VOL
      ? vol + " is not plugged in."
      : "Could not list " + path + " — " + e.message;
    return;
  }

  fbVol = data.vol || vol;
  fbPath = data.path || path;
  renderCrumbs(fbVol, fbPath);
  $("fb-drop-dest").textContent = (fbVol === SD_VOL ? "" : fbVol + ":") + fbPath;
  fbListing = { data, path };
  renderListing();
}

function renderListing() {
  const { data, path } = fbListing;
  const entries = (data.entries || []).slice().sort(compareEntries);
  fbNames = new Set(entries.filter((e) => !e.dir).map((e) => e.name));

  const tbody = $("fb-rows");
  tbody.textContent = "";
  const frag = document.createDocumentFragment();
  for (const e of entries) {
    const childPath = normPath(path + "/" + e.name);
    const tr = document.createElement("tr");

    const tdName = document.createElement("td");
    const wrap = document.createElement("span");
    wrap.className = "fname";
    const ic = document.createElement("span");
    ic.className = "ic " + (e.dir ? "dir" : "file");
    ic.textContent = fileIcon(e.name, e.dir);
    wrap.appendChild(ic);
    let nm;
    if (e.dir) {
      nm = document.createElement("a");
      nm.href = filesHash(childPath, fbVol);
      nm.textContent = e.name;
    } else if (isRunnable(e.name)) {
      nm = nameLink(e.name, runVerb(e.name) + " " + e.name,
                    () => runFile(childPath, e.name));
    } else if (e.edit) {
      nm = nameLink(e.name, "Edit " + e.name,
                    () => editFile(childPath, e.name));
    } else {
      nm = document.createElement("span");
      nm.textContent = e.name;
    }
    nm.classList.add("nm");
    wrap.appendChild(nm);
    tdName.appendChild(wrap);

    // Size and date sit under the name on a phone, where their own columns
    // are hidden.
    const meta = [e.dir ? "" : fmtBytes(e.size),
                  e.mtime ? shortTime(e.mtime) : ""].filter(Boolean).join(" · ");
    if (meta) {
      const sub = document.createElement("div");
      sub.className = "fmeta";
      sub.textContent = meta;
      tdName.appendChild(sub);
    }

    const tdSize = document.createElement("td");
    tdSize.className = "col-size";
    tdSize.textContent = e.dir ? "—" : fmtBytes(e.size);

    const tdMod = document.createElement("td");
    tdMod.className = "col-mod";
    tdMod.textContent = e.mtime ? e.mtime.replace("T", " ") : "";

    const tdAct = document.createElement("td");
    tdAct.className = "col-act";
    const actions = actionsButton(e, childPath);
    if (actions) tdAct.appendChild(actions);

    tr.append(tdName, tdSize, tdMod, tdAct);
    frag.appendChild(tr);
  }
  tbody.appendChild(frag);

  if (!entries.length) {
    $("fb-status").textContent = "Empty folder.";
  } else if (data.truncated) {
    $("fb-status").textContent = entries.length + " entries (list truncated).";
  } else {
    $("fb-status").textContent = entries.length + " item" + (entries.length === 1 ? "" : "s") + ".";
  }
}

// ---- run (autostart) ----

async function runFile(path, name) {
  $("fb-status").className = "msg";
  $("fb-status").textContent = "Starting " + name + "…";
  try {
    await api.autostart(fbVol, path);
  } catch (e) {
    $("fb-status").className = "msg err";
    $("fb-status").textContent = "Could not start " + name + " — " + e.message;
    return;
  }
  $("fb-status").textContent = "Started " + name + ".";
}

// ---- attach to a drive ----

// Attaches without a reset or autostart, for changing disks while a program
// runs. The device only queues it, so status is read back to see whether it
// went in. With no unit, asks for one.
async function attachFile(path, name, unit) {
  if (unit === undefined) {
    const input = prompt("Attach “" + name + "” to which drive? (8, 9, 10 or 11)", "9");
    if (input === null) return;
    unit = Number(input.trim());
    if (![8, 9, 10, 11].includes(unit)) {
      showError("“" + input + "” is not a drive: use 8, 9, 10 or 11.");
      return;
    }
  }
  $("fb-status").className = "msg";
  $("fb-status").textContent = "Attaching " + name + " to drive " + unit + "…";
  try {
    await api.attachDisk(unit, fbVol, path);
  } catch (e) {
    showError("Could not attach " + name + " — " + e.message);
    return;
  }
  // The device checks its drives a few times a second.
  for (let i = 0; i < 4; i++) {
    await new Promise((r) => setTimeout(r, 600));
    let status;
    try {
      status = await api.getStatus();
    } catch (e) {
      continue;
    }
    const drive = (status.drives || []).find((d) => d.unit === unit);
    if (drive && drive.vol === fbVol && drive.path === path) {
      $("fb-status").textContent = "Attached " + name + " to drive " + unit + ".";
      return;
    }
  }
  showError("Drive " + unit + " did not take " + name +
            ". Check the drive is enabled and can read this kind of image.");
}

// ---- edit ----

async function editFile(path, name) {
  const result = await openEditor({ vol: fbVol, path, name });
  if (!result.saved) return;
  if (result.rebooting) {
    $("fb-status").className = "msg";
    $("fb-status").textContent = "Saved " + name + ". BMC64 is rebooting.";
    return;
  }
  await loadDir(fbPath);
  $("fb-status").textContent =
    "Saved " + name + ". Changes take effect after the next reboot.";
}

// ---- BASIC programs ----

// A BASIC program can't be bigger than the memory from its load address to
// the end of BASIC RAM ($A000), plus the two load address bytes.
const BASIC_FILE_MAX = 0xa000 - LOAD_ADDRESS + 2;

async function newBasic() {
  const result = await openBasicEditor({ vol: fbVol, dir: fbPath });
  await savedBasic(result);
}

async function editListing(path, e) {
  if (e.size > BASIC_FILE_MAX) {
    showError(e.name + " is too big to be a BASIC program.");
    return;
  }
  $("fb-status").className = "msg";
  $("fb-status").textContent = "Reading " + e.name + "…";
  let parsed;
  try {
    parsed = parsePrg(new Uint8Array(await api.readFile(fbVol, path)));
  } catch (err) {
    showError("Could not read " + e.name + " — " + err.message);
    return;
  }
  if (!parsed) {
    showError(e.name + " is not a C64 BASIC program, so it has no listing to edit.");
    return;
  }
  $("fb-status").textContent = "";
  const result = await openBasicEditor({
    vol: fbVol, dir: fbPath, path, name: e.name, parsed,
  });
  await savedBasic(result);
}

async function savedBasic(result) {
  if (!result.saved) return;
  await loadDir(fbPath);
  $("fb-status").textContent =
    "Saved " + result.name + " (" + result.size + " bytes).";
}

// ---- delete ----

async function deleteEntry(path, name, isDir) {
  const question = isDir
    ? "Delete the folder “" + name + "” and everything in it?\n\n" +
      "Detach any disk image inside it first. This cannot be undone."
    : "Delete “" + name + "”?\n\nThis cannot be undone.";
  if (!confirm(question)) return;
  $("fb-status").className = "msg";
  $("fb-status").textContent = "Deleting " + name + "…";
  try {
    await api.deleteFile(fbVol, path, { recursive: isDir });
  } catch (e) {
    $("fb-status").className = "msg err";
    $("fb-status").textContent = "Could not delete " + name + " — " + e.message;
    return;
  }
  loadDir(fbPath);
}

// ---- new folder / rename ----

// A folder or file name is one path segment; the device checks the rest.
const hasSlash = (name) => /[\/\\]/.test(name);

function showError(text) {
  $("fb-status").className = "msg err";
  $("fb-status").textContent = text;
}

async function makeFolder() {
  const input = prompt("New folder name:");
  if (input === null) return;
  const name = input.trim();
  if (!name) return;
  if (hasSlash(name) || /^\.+$/.test(name)) {
    showError("“" + name + "” is not a valid folder name.");
    return;
  }
  $("fb-status").className = "msg";
  $("fb-status").textContent = "Creating " + name + "…";
  try {
    await api.makeDir(fbVol, normPath(fbPath + "/" + name));
  } catch (e) {
    showError("Could not create " + name + " — " + e.message);
    return;
  }
  await loadDir(fbPath);
  $("fb-status").textContent = "Created folder " + name + ".";
}

async function renameEntry(path, name) {
  const input = prompt("Rename “" + name + "” to:", name);
  if (input === null) return;
  const newName = input.trim();
  if (!newName || newName === name) return;
  if (hasSlash(newName) || /^\.+$/.test(newName)) {
    showError("“" + newName + "” is not a valid name.");
    return;
  }
  $("fb-status").className = "msg";
  $("fb-status").textContent = "Renaming " + name + "…";
  try {
    await api.renameEntry(fbVol, path, newName);
  } catch (e) {
    showError("Could not rename " + name + " — " + e.message);
    return;
  }
  await loadDir(fbPath);
  $("fb-status").textContent = "Renamed " + name + " to " + newName + ".";
}

// ---- upload ----

function uploadOne(file, overwrite) {
  return api.upload(fbVol, normPath(fbPath + "/" + file.name), file, {
    overwrite,
    onProgress: (frac) => {
      $("fb-status").textContent =
        "Uploading " + file.name + " — " + Math.round(frac * 100) + "%";
    },
  });
}

// Returns "ok" or "skipped"; throws on real failure.
async function uploadWithRetry(file, overwrite) {
  try {
    await uploadOne(file, overwrite);
    return "ok";
  } catch (e) {
    if (e.conflict && !overwrite) {
      if (!confirm("“" + file.name + "” already exists here. Overwrite it?")) {
        return "skipped";
      }
      await uploadOne(file, true);
      return "ok";
    }
    throw e;
  }
}

// Disables both ways in (the Upload… button and the sidebar drop zone)
// while an upload runs.
let uploading = false;

function setUploading(busy) {
  uploading = busy;
  $("fb-upload").disabled = busy;
  $("fb-drop-file").disabled = busy;
  $("fb-upload-btn").classList.toggle("disabled", busy);
  $("fb-drop").classList.toggle("disabled", busy);
  $("fb-upload").value = "";
  $("fb-drop-file").value = "";
}

async function uploadFiles(fileList) {
  const files = Array.from(fileList || []);
  if (!files.length || uploading) return;

  const clashes = files.filter((f) => fbNames.has(f.name));
  if (clashes.length && !confirm(
      "These file" + (clashes.length === 1 ? "" : "s") +
      " already exist here and will be overwritten:\n\n" +
      clashes.map((f) => f.name).join("\n") + "\n\nContinue?")) {
    $("fb-upload").value = "";
    $("fb-drop-file").value = "";
    return;
  }
  const overwriteNames = new Set(clashes.map((f) => f.name));

  setUploading(true);
  $("fb-status").className = "msg";
  let done = 0;
  let skipped = 0;
  for (const f of files) {
    try {
      const result = await uploadWithRetry(f, overwriteNames.has(f.name));
      if (result === "skipped") skipped++;
      else done++;
    } catch (e) {
      $("fb-status").className = "msg err";
      $("fb-status").textContent = "Upload of " + f.name + " failed — " + e.message;
      break;
    }
  }
  setUploading(false);
  if (done + skipped === files.length) {
    let msg = "Uploaded " + done + " file" + (done === 1 ? "" : "s") + ".";
    if (skipped) msg += " Skipped " + skipped + " (not overwritten).";
    $("fb-status").textContent = msg;
  }
  loadDir(fbPath);
}

export function initFiles() {
  $("fb-up").addEventListener("click", () => {
    location.hash = filesHash(parentPath(pathFromHash()), volFromHash());
  });
  $("fb-refresh").addEventListener("click", () => {
    loadDrives();
    loadDir(pathFromHash());
  });
  loadDrives();
  window.addEventListener("hashchange", renderDrives);
  $("fb-mkdir").addEventListener("click", makeFolder);
  $("fb-newbasic").addEventListener("click", newBasic);
  $("fb-upload").addEventListener("change", (e) => uploadFiles(e.target.files));
  $("fb-drop-file").addEventListener("change", (e) => uploadFiles(e.target.files));

  dropTarget($("fb-drop"));
  dropTarget($("fb-card"));

  for (const b of document.querySelectorAll(".fb-sort-h")) {
    b.type = "button";
    b.addEventListener("click", () => sortBy(b.dataset.sort));
  }
  $("fb-sort").addEventListener("change", (e) => {
    const [key, dir] = e.target.value.split(":");
    setSort(key, Number(dir));
  });
  showSort();
}

// Files dropped on `el` upload to the current folder. Only file drags are
// taken, so dragging text around the page doesn't light it up.
function dropTarget(el) {
  const isFiles = (e) => Array.from(e.dataTransfer.types || []).includes("Files");
  el.addEventListener("dragover", (e) => {
    if (!isFiles(e)) return;
    e.preventDefault();
    el.classList.add("over");
  });
  // dragleave also fires when moving onto a child; ignore that.
  el.addEventListener("dragleave", (e) => {
    if (!el.contains(e.relatedTarget)) el.classList.remove("over");
  });
  el.addEventListener("drop", (e) => {
    if (!isFiles(e)) return;
    e.preventDefault();
    el.classList.remove("over");
    uploadFiles(droppedFiles(e.dataTransfer));
  });
}

// Folders can't be uploaded; a dropped one shows up as a bogus empty file, so
// leave it out.
function droppedFiles(dt) {
  const items = Array.from(dt.items || []);
  if (!items.length || !items[0].webkitGetAsEntry) return dt.files;
  const files = [];
  let folders = 0;
  for (const item of items) {
    if (item.kind !== "file") continue;
    const entry = item.webkitGetAsEntry();
    if (entry && entry.isDirectory) { folders++; continue; }
    const f = item.getAsFile();
    if (f) files.push(f);
  }
  if (folders) {
    $("fb-status").className = "msg err";
    $("fb-status").textContent = "Folders can't be uploaded — skipped " + folders + ".";
  }
  return files;
}
