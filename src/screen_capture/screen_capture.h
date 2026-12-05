//
// screen_capture.h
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
// PNG screen captures, from BMA800XL, adapted for BMC64: the emulator's
// picture as it is shown (the frame buffer layer's source region, before
// scaling or the CRT shader) saved in /screencaptures/<machine>/ on the SD
// card. The web UI asks for one through the request functions; the emulator
// main loop takes the request and saves it between frames.
//

#ifndef BMC64_SCREEN_CAPTURE_H
#define BMC64_SCREEN_CAPTURE_H

#include "screen_capture_name.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SCREEN_CAPTURE_DIR "/screencaptures"
// SCREEN_CAPTURE_DIR/<machine>/NNNNNN-label.png and its NUL.
#define SCREEN_CAPTURE_MACHINE_MAX 16
#define SCREEN_CAPTURE_PATH_MAX                                  \
  (sizeof(SCREEN_CAPTURE_DIR) + SCREEN_CAPTURE_MACHINE_MAX + 1 + \
   SCREEN_CAPTURE_FILENAME_MAX)

enum screen_capture_result {
  SCREEN_CAPTURE_PENDING,
  SCREEN_CAPTURE_SAVED,
  SCREEN_CAPTURE_FAILED,
  SCREEN_CAPTURE_TIMED_OUT
};

// Emulator main loop only, between frames. Saves the frame on FB_LAYER_*
// layer as SCREEN_CAPTURE_DIR/machine/NNNNNN-label.png and puts that path in
// path. machine is shorter than SCREEN_CAPTURE_MACHINE_MAX. Returns nonzero
// when it is saved; failures are logged.
int screen_capture_save(int layer, const char *machine, const char *label,
                        char path[SCREEN_CAPTURE_PATH_MAX]);

// For the web UI. Returns nonzero if the request was queued; only the
// caller that queued it may collect its result. With timeout nonzero, a
// request that hasn't finished is given up (SCREEN_CAPTURE_TIMED_OUT).
int screen_capture_request(void);
// path gets the saved file's path.
enum screen_capture_result screen_capture_collect(
    char path[SCREEN_CAPTURE_PATH_MAX], int timeout);

// For the emulator main loop: nonzero if a web UI request was waiting and
// is now being saved, which screen_capture_finish_request then reports.
int screen_capture_take_request(void);
void screen_capture_finish_request(int saved, const char *path);

#ifdef __cplusplus
}
#endif

#endif
