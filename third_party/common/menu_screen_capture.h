/*
 * menu_screen_capture.h
 *
 * BMC64 - A bare metal Commodore emulator for Raspberry Pi
 * Copyright (C) 2026 aminch <https://github.com/aminch>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef RASPI_MENU_SCREEN_CAPTURE_H
#define RASPI_MENU_SCREEN_CAPTURE_H

#include "../../src/screen_capture/screen_capture.h"

// The Screen Capture function (hotkeys, USB buttons, GPIO) and the web UI's
// requests for one. See src/screen_capture/screen_capture.h.

// Saves the active display as a PNG in /screencaptures/<machine>/ and shows
// the filename, or the failure, on screen. path (optional) gets the file's
// path. Main loop only. Returns nonzero when saved.
int menu_screen_capture(char path[SCREEN_CAPTURE_PATH_MAX]);

// Takes a screen capture the web UI asked for, if there is one. Main loop.
void menu_screen_capture_poll(void);

#endif
