//
// dashboard.js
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
// Dashboard view and the Pi/system controls: status polling, hardware and
// storage meters, the drives' disk images, and the reboot / shut down /
// hard reset / disable-web-UI actions.
//

import { $, fmtUptime, fmtKB } from "./util.js";
import * as api from "./api.js";
import { machineDisplayName, setMachine, canDetachCart } from "./machine.js";
import { popupConfirm } from "./popup-dialog.js";

// ---- status polling (polite: back off on failure, pause when hidden) ----

const POLL_OK_MS = 5000;
const POLL_FAIL_MS = 12000;
let pollTimer = null;
let rebooting = false;
// Set once a shut down has been sent; the page then stays offline.
let shutDown = false;

function setConn(ok, text) {
  $("sys-dot").className = "dot " + (ok ? "ok" : "bad");
  $("sys-state").textContent = text || (ok ? "System Online" : "Offline");
}

function renderTemp(t) {
  const wrap = $("d-tempmeter");
  if (t == null || isNaN(Number(t))) { wrap.hidden = true; return; }
  t = Number(t);
  const cls = t >= 80 ? "v-bad" : t >= 70 ? "v-warn" : "v-ok";
  const val = $("d-temp");
  val.textContent = t.toFixed(1) + " °C";
  val.className = cls;
  const bar = $("d-temp-bar");
  bar.style.width = Math.max(0, Math.min(100, ((t - 30) / 60) * 100)) + "%";
  bar.style.background =
    t >= 80 ? "var(--red)" : t >= 70 ? "var(--amber)" : "var(--green)";
  wrap.hidden = false;
}

// Raspberry Pi get_throttled bits. Bits 0-3 are the current state; bits
// 16-19 latch "has happened since boot" and only clear on reboot, so
// each is shown on its own row rather than mixed into the live value.
const BIT_UNDERVOLT_NOW = 1 << 0;
const BIT_FREQ_CAP_NOW = 1 << 1;
const BIT_THROTTLED_NOW = 1 << 2;
const BIT_SOFT_TEMP_NOW = 1 << 3;
const BIT_UNDERVOLT_EVER = 1 << 16;
const BIT_FREQ_CAP_EVER = 1 << 17;
const BIT_THROTTLED_EVER = 1 << 18;
const BIT_SOFT_TEMP_EVER = 1 << 19;

// el gets "Yes (<detail>)" / "No"; bad rows use `cls`, "No" is always ok.
function yesNo(id, bad, cls, hex, detail) {
  const el = $(id);
  el.textContent = bad ? ("Yes" + (detail ? " — " + detail : "")) : "No";
  el.className = bad ? cls : "v-ok";
  el.title = "get_throttled: 0x" + hex;
}

function renderThermalFlags(raw) {
  const ids = ["d-uv", "d-uv-boot", "d-thr", "d-thr-boot"];
  if (raw == null) {
    ids.forEach((id) => { const e = $(id); e.textContent = "—"; e.className = ""; e.title = ""; });
    return;
  }
  const b = Number(raw) >>> 0;
  const hex = b.toString(16);

  yesNo("d-uv", b & BIT_UNDERVOLT_NOW, "v-bad", hex);
  yesNo("d-uv-boot", b & BIT_UNDERVOLT_EVER, "v-warn", hex);

  let detail = "";
  if (!(b & BIT_THROTTLED_NOW) && (b & BIT_FREQ_CAP_NOW)) detail = "turbo capped";
  else if (!(b & BIT_THROTTLED_NOW) && (b & BIT_SOFT_TEMP_NOW)) detail = "1.2 GHz, warm";
  yesNo("d-thr", b & (BIT_THROTTLED_NOW | BIT_FREQ_CAP_NOW | BIT_SOFT_TEMP_NOW),
        (b & BIT_THROTTLED_NOW) ? "v-bad" : "v-warn", hex, detail);

  yesNo("d-thr-boot",
        b & (BIT_THROTTLED_EVER | BIT_FREQ_CAP_EVER | BIT_SOFT_TEMP_EVER),
        "v-warn", hex);
}

function scheduleStatus(ms) {
  clearTimeout(pollTimer);
  pollTimer = null;
  if (document.hidden) return;
  pollTimer = setTimeout(pollStatus, ms);
}

async function pollStatus() {
  let ok = false;
  try {
    const s = await api.getStatus();
    ok = true;

    $("sc-uptime").textContent = fmtUptime(s.uptime_secs);
    $("sc-ip").textContent = s.ip || "—";
    $("sc-ver").textContent = s.version ? "v" + s.version : "—";

    renderTemp(s.soc_temp_c);
    renderThermalFlags(s.throttled);

    $("i-host").textContent = s.hostname || "—";
    $("i-ip").textContent = s.ip || "—";
    setMachine(s);
    $("i-machine").textContent = s.machine ? machineDisplayName() : "—";
    $("qa-reset-sub").textContent = "Reset the " + machineDisplayName();
    $("i-profile").textContent = !s.profile_id ? "—"
      : s.profile_id === "main" ? (s.profiles_in_use ? "Main" : "Main (no profile)")
      : s.profile_name || s.profile_id;
    $("i-model").textContent = s.model || "—";
    $("i-net").textContent = s.net_text || ("status " + s.net_status);
    $("i-ver").textContent = s.version ? "BMC64 v" + s.version : "—";
    $("i-uptime").textContent = fmtUptime(s.uptime_secs);
    renderDrives(s.drives, s.cart);

    if (rebooting) {
      rebooting = false;
      $("action-msg").className = "msg";
      $("action-msg").textContent = "BMC64 is back online.";
      $("qa-reboot").disabled = false;
      $("nav-reboot").disabled = false;
    }
  } catch (e) {
    if (e.status === 401) {
      setConn(false, "Locked");
      $("action-msg").className = "msg err";
      $("action-msg").textContent =
        "Authentication required. Reload the page and enter the Web UI PIN.";
      clearTimeout(pollTimer);
      pollTimer = null;
      return;
    }
    /* otherwise keep last known values */
  }
  setConn(ok);
  scheduleStatus(ok ? POLL_OK_MS : POLL_FAIL_MS);
}

export function startStatusPolling() {
  pollStatus();
}

// Poll again shortly, to show the result of a queued change.
export function pollStatusSoon() {
  scheduleStatus(800);
}

// ---- drives ----

// One row: label, image name (or "empty") and, while something is
// attached, a Detach button running `detach`.
function driveRow(box, label, image, detach) {
  const unit = document.createElement("span");
  unit.className = "unit";
  unit.textContent = label;
  const img = document.createElement("span");
  const name = image && image.path ? image.path.split("/").pop() : "";
  img.className = "img" + (name ? "" : " empty");
  img.textContent = name || "empty";
  if (name) img.title = (image.vol && image.vol !== "SD" ? image.vol + ":" : "") + image.path;
  box.append(unit, img);
  if (name) {
    const b = document.createElement("button");
    b.className = "btn";
    b.textContent = "Detach";
    b.title = "Detach " + name;
    b.addEventListener("click", () => detach(b, name));
    box.appendChild(b);
  } else {
    box.appendChild(document.createElement("span"));
  }
}

// Drives 8-11 and the cartridge, from "drives" and "cart" in /api/status
// (left out by devices too old to have them, which hides the card). The
// cartridge row is only shown on machines with a cartridge port.
function renderDrives(drives, cart) {
  const card = $("d-drives-card");
  card.hidden = !Array.isArray(drives);
  if (card.hidden) return;
  const box = $("d-drives");
  box.textContent = "";
  for (const d of drives) {
    driveRow(box, "Drive " + d.unit, d, (b) => detachDrive(d.unit, b));
  }
  if (canDetachCart()) {
    driveRow(box, "Cartridge", cart, detachCart);
  }
}

function driveMsg(text, err) {
  $("drive-msg").className = "msg" + (err ? " err" : "");
  $("drive-msg").textContent = text;
}

async function detachDrive(unit, button) {
  button.disabled = true;
  try {
    await api.detachDisk(unit);
    driveMsg("Detached drive " + unit + ".");
  } catch (e) {
    driveMsg("Could not detach drive " + unit + " — " + e.message, true);
    button.disabled = false;
    return;
  }
  pollStatusSoon();
}

async function detachCart(button, name) {
  if (!(await popupConfirm({
    title: "Detach " + name + "?",
    text: "This may reset the " + machineDisplayName() + ".",
    ok: "Detach",
  }))) return;
  button.disabled = true;
  try {
    await api.detachCart();
    driveMsg("Detached " + name + ".");
  } catch (e) {
    driveMsg("Could not detach " + name + " — " + e.message, true);
    button.disabled = false;
    return;
  }
  pollStatusSoon();
}

// A storage bar for the SD card and each USB stick plugged in.
export async function refreshVolumes() {
  const box = $("d-storage");
  let volumes;
  try {
    volumes = (await api.getVolumes()).volumes || [];
  } catch (e) {
    volumes = [];
  }
  box.textContent = "";
  for (const v of volumes) {
    if (!v.total_kb) continue;
    const meter = document.createElement("div");
    meter.className = "meter";
    const top = document.createElement("div");
    top.className = "meter-top";
    const label = document.createElement("span");
    label.textContent = (v.kind === "sdcard" ? "SD" : v.id) + " storage";
    const text = document.createElement("span");
    text.textContent = fmtKB(v.free_kb) + " free of " + fmtKB(v.total_kb);
    top.append(label, text);
    const bar = document.createElement("div");
    bar.className = "bar";
    const fill = document.createElement("div");
    fill.className = "bar-fill";
    const pct = Math.min(100, Math.round(((v.total_kb - v.free_kb) / v.total_kb) * 100));
    fill.style.width = pct + "%";
    bar.appendChild(fill);
    meter.append(top, bar);
    box.appendChild(meter);
  }
}

// ---- power / web UI actions ----

// Send the reboot command without asking; the caller has already confirmed.
export async function rebootNow() {
  rebooting = true;
  $("qa-reboot").disabled = true;
  $("nav-reboot").disabled = true;
  $("action-msg").className = "msg";
  $("action-msg").textContent = "Sending reboot command…";
  try {
    await api.reboot();
  } catch (e) {
    /* the connection usually drops as it reboots; that is expected */
  }
  $("action-msg").textContent = "BMC64 is rebooting. This page will reconnect automatically.";
  scheduleStatus(POLL_FAIL_MS);
}

async function doReboot() {
  if (!(await popupConfirm({
    title: "Reboot BMC64 now?",
    text: "Any unsaved emulator state will be lost.",
    ok: "Reboot",
  }))) return;
  await rebootNow();
}

async function doShutdown() {
  if (!(await popupConfirm({
    title: "Shut down BMC64 now?",
    text: "Disk images are saved first. Any other unsaved emulator state is lost, " +
          "and BMC64 stays off until its power is switched off and on again.",
    ok: "Shut down",
    danger: true,
  }))) return;
  for (const id of ["qa-shutdown", "nav-shutdown", "qa-reboot", "nav-reboot"]) {
    $(id).disabled = true;
  }
  $("action-msg").className = "msg";
  $("action-msg").textContent = "Sending shut down command…";
  try {
    await api.shutdown();
  } catch (e) {
    if (e.status) {
      $("action-msg").className = "msg err";
      $("action-msg").textContent = "Could not shut down — " + e.message;
      for (const id of ["qa-shutdown", "nav-shutdown", "qa-reboot", "nav-reboot"]) {
        $(id).disabled = false;
      }
      return;
    }
    /* no answer: the connection dropped as it went down */
  }
  shutDown = true;
  clearTimeout(pollTimer);
  pollTimer = null;
  setConn(false, "Off");
  $("action-msg").textContent =
    "BMC64 is shutting down. Once its screen goes blank it is safe to " +
    "remove power. Reload this page after switching it on again.";
}

async function doHardReset() {
  if (!(await popupConfirm({ title: "Hard reset the emulated machine now?", ok: "Hard reset" }))) return;
  $("qa-reset").disabled = true;
  $("action-msg").className = "msg";
  $("action-msg").textContent = "Sending hard reset…";
  try {
    await api.hardReset();
    $("action-msg").textContent = "Machine reset.";
  } catch (e) {
    $("action-msg").className = "msg err";
    $("action-msg").textContent = "Hard reset failed — " + e.message;
  }
  $("qa-reset").disabled = false;
}

async function disableWebUi() {
  if (!(await popupConfirm({
    title: "Disable the Web UI now?",
    text: "The server stops immediately. It starts again after the next reboot " +
          "unless you also turn it off in the Network menu.",
    ok: "Disable",
    danger: true,
  }))) return;
  $("qa-disable").disabled = true;
  $("action-msg").className = "msg";
  $("action-msg").textContent = "Stopping the Web UI…";
  try {
    await api.disableWebUi();
  } catch (e) {
    $("action-msg").className = "msg err";
    $("action-msg").textContent = "Could not stop the Web UI — " + e.message;
    $("qa-disable").disabled = false;
    return;
  }
  clearTimeout(pollTimer);
  pollTimer = null;
  setConn(false, "Stopped");
  $("action-msg").textContent =
    "Web UI stopped. This page is now offline; it returns after the next " +
    "reboot unless disabled in the Network menu.";
}

async function takeScreenCapture() {
  const button = $("qa-capture");
  const message = $("action-msg");
  button.disabled = true;
  message.className = "msg";
  message.textContent = "Taking screen capture…";
  try {
    const { path, name } = await api.takeScreenCapture();
    // "/screencaptures/C64/000001-c64.png": open that machine's folder.
    const folder = path.split("/")[2] || "";
    const link = document.createElement("a");
    link.href = "#/screen-captures/" + encodeURIComponent(folder);
    link.textContent = "Screen Captures";
    message.replaceChildren("Saved " + name + ". View ", link, ".");
  } catch (e) {
    message.className = "msg err";
    message.textContent = "Screen capture failed — " + e.message;
  } finally {
    button.disabled = false;
  }
}

export function initDashboard() {
  $("qa-reboot").addEventListener("click", doReboot);
  $("nav-reboot").addEventListener("click", doReboot);
  $("qa-shutdown").addEventListener("click", doShutdown);
  $("nav-shutdown").addEventListener("click", doShutdown);
  $("qa-reset").addEventListener("click", doHardReset);
  $("qa-capture").addEventListener("click", takeScreenCapture);
  $("qa-disable").addEventListener("click", disableWebUi);

  document.addEventListener("visibilitychange", () => {
    if (document.hidden) { clearTimeout(pollTimer); pollTimer = null; }
    else if (!shutDown) pollStatus();
  });
}
