//
// api.js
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
// Every call to the device's /api/* endpoints lives here, so the other
// modules deal only in plain values and ApiError. docs/API.md is the
// contract; keep the two in step.
//

export class ApiError extends Error {
  constructor(status, detail) {
    super(status === 401
      ? "authentication required — reload the page and enter the PIN"
      : "HTTP " + status + (detail ? " " + detail : ""));
    this.status = status;
  }
}

async function check(r) {
  if (!r.ok) throw new ApiError(r.status, (await r.text()).trim());
  return r;
}

async function getJson(url) {
  return (await check(await fetch(url, { cache: "no-store" }))).json();
}

async function post(url, init) {
  await check(await fetch(url, { method: "POST", ...init }));
}

const fsQuery = (vol, path) =>
  "vol=" + encodeURIComponent(vol) + "&path=" + encodeURIComponent(path);

// Required by the device on every call that changes the card's config or
// layout (see webui.cpp); it keeps other sites from triggering them.
const WEB_HEADER = { "X-BMC64-Web": "1" };

// ---- status ----

export const getStatus = () => getJson("/api/status");
export const getVolumes = () => getJson("/api/volumes");

export const reboot = () => post("/api/reboot", { headers: WEB_HEADER });
export const shutdown = () => post("/api/shutdown", { headers: WEB_HEADER });
export const hardReset = () => post("/api/reset");
export const disableWebUi = () => post("/api/webui/disable");
// Saves a screen capture on the card; resolves to
// { vol, path, name } once it is written.
export async function takeScreenCapture() {
  const r = await check(await fetch("/api/screen-capture", {
    method: "POST", headers: WEB_HEADER,
  }));
  return r.json();
}

// Every profile file's text in one go: { vol, folder, ids, truncated,
// files: { path: text } } (webui_profiles.h).
export const getProfileFiles = () => getJson("/api/profiles/files");

// Switch to (or, with `once`, Start once) a profile; BMC64 restarts into it.
export const startProfile = (id, once) =>
  post("/api/profiles/start?id=" + encodeURIComponent(id) + "&once=" + (once ? 1 : 0),
       { headers: WEB_HEADER });

// ---- files ----

// No vol: the card, whose name the listing gives.
export const listDir = (vol, path) =>
  getJson("/api/fs/list?" + (vol ? fsQuery(vol, path)
                                 : "path=" + encodeURIComponent(path)));

export const downloadUrl = (vol, path) =>
  "/api/fs/download?" + fsQuery(vol, path);

// The file's bytes, as an ArrayBuffer.
export async function readFile(vol, path) {
  const r = await check(await fetch(downloadUrl(vol, path), { cache: "no-store" }));
  return r.arrayBuffer();
}

// With `recursive`, a folder is deleted together with everything in it.
export const deleteFile = (vol, path, { recursive = false } = {}) =>
  post("/api/fs/delete?" + fsQuery(vol, path) + (recursive ? "&recursive=1" : ""),
       recursive ? { headers: WEB_HEADER } : undefined);

export const autostart = (vol, path) =>
  post("/api/fs/autostart?" + fsQuery(vol, path));

// ---- drives and cartridge ----
// Queued for the emulator; "drives" in getStatus() shows the outcome.

// Attach a disk image to drive `unit` (8-11) with no reset or autostart.
export const attachDisk = (unit, vol, path) =>
  post("/api/drive/attach?unit=" + unit + "&" + fsQuery(vol, path),
       { headers: WEB_HEADER });

export const detachDisk = (unit) =>
  post("/api/drive/detach?unit=" + unit, { headers: WEB_HEADER });

// Only where status.caps.cart_detach is true.
export const detachCart = () =>
  post("/api/cart/detach", { headers: WEB_HEADER });

// Replace an editable config file with `text`.
export const saveFile = (vol, path, text) =>
  post("/api/fs/save?" + fsQuery(vol, path), {
    headers: WEB_HEADER,
    body: text,
  });

// Create the folder `path` (its parent must exist).
export const makeDir = (vol, path) =>
  post("/api/fs/mkdir?" + fsQuery(vol, path), { headers: WEB_HEADER });

// Rename the file or folder at `path` to `newName`, in the same folder.
export const renameEntry = (vol, path, newName) =>
  post("/api/fs/rename?" + fsQuery(vol, path) +
       "&to=" + encodeURIComponent(newName), { headers: WEB_HEADER });

// The file's original modified time as local "YYYY-MM-DDTHH:MM:SS" (FAT
// stores no time zone, and the file list shows the stored value as-is).
function localMtime(file) {
  if (!file.lastModified) return "";
  const d = new Date(file.lastModified);
  const p = (n) => String(n).padStart(2, "0");
  return d.getFullYear() + "-" + p(d.getMonth() + 1) + "-" + p(d.getDate()) +
    "T" + p(d.getHours()) + ":" + p(d.getMinutes()) + ":" + p(d.getSeconds());
}

// Upload `file` to `path`. XHR rather than fetch so we get progress events.
// A rejected promise carries `.conflict = true` when the file already exists.
export function upload(vol, path, file, { overwrite = false, onProgress } = {}) {
  return new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest();
    const mtime = localMtime(file);
    xhr.open("POST", "/api/fs/upload?" + fsQuery(vol, path) +
      (mtime ? "&mtime=" + encodeURIComponent(mtime) : "") +
      (overwrite ? "&overwrite=1" : ""));
    xhr.upload.onprogress = (e) => {
      if (e.lengthComputable && onProgress) onProgress(e.loaded / e.total);
    };
    xhr.onload = () => {
      if (xhr.status >= 200 && xhr.status < 300) { resolve(); return; }
      const bodyText = (xhr.responseText || "").trim();
      const err = new ApiError(xhr.status, bodyText);
      if (xhr.status === 409 && /exist/i.test(bodyText)) err.conflict = true;
      reject(err);
    };
    xhr.onerror = () => reject(new Error("network error"));
    xhr.send(file);
  });
}
