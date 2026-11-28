//
// machine.js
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
// The machine BMC64 is running and what the web UI can do on it, from the
// "machine" and "caps" of /api/status (webui_machine.cpp on the device).
//

import * as api from "./api.js";
import { machineLabel } from "./profiles_data.js";
import { setC64Section } from "./profile_summary.js";

// Nothing is offered until the device has answered.
let current = { name: "", run: new Set(), basic: "", cartDetach: false };

// Takes the machine from a /api/status answer.
export function setMachine(status) {
  const caps = (status && status.caps) || {};
  current = {
    name: (status && status.machine) || "",
    run: new Set((caps.run || []).map((t) => String(t).toLowerCase())),
    basic: caps.basic || "",
    cartDetach: caps.cart_detach === true,
  };
  setC64Section(caps.c64_section);
}

// Asks the device once; on failure the status polling fills it in later.
export async function loadMachine() {
  try {
    setMachine(await api.getStatus());
  } catch (e) {
    /* keep what we have */
  }
}

// Machine name as profiles use it, e.g. "C64" or "Plus4".
export const machineName = () => current.name;

// Name for display, e.g. "Plus/4".
export const machineDisplayName = () => machineLabel(current.name) || "machine";

// Whether Autostart accepts files with this extension.
export const canRun = (ext) => current.run.has(String(ext).toLowerCase());

// Whether the cartridge can be detached from the web UI on this machine.
export const canDetachCart = () => current.cartDetach;

// Whether the BASIC listing editor works on this machine.
export const hasBasicEditor = () => current.basic !== "";
