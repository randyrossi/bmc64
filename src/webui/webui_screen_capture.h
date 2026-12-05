//
// webui_screen_capture.h
//
// BMA800XL - A bare metal Atari 800XL emulator for Raspberry Pi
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
// Taking a screen capture from the web UI, from BMA800XL, adapted for BMC64.
//

#ifndef _webui_screen_capture_h
#define _webui_screen_capture_h

class CSocket;

// POST /api/screen-capture: asks the emulator main loop for a screen capture
// (src/screen_capture/) and waits up to 5 seconds for it.
//
//   200 {"ok":true,"vol":"SD","path":"/screencaptures/C64/000001-c64.png",
//        "name":"000001-c64.png"}
//   409 another capture is being taken
//   500 it could not be saved (the emulator's log says why)
//   504 no answer in time
void WebUiScreenCapture(CSocket *socket);

#endif
