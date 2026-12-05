//
// screen_capture_name.h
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
// BMA800XL's screen capture filename convention, adapted for BMC64:
// NNNNNN-label.png, where the label comes from the attached media's
// filename. Free of Circle and the emulators, so tools/screen_capture_test
// runs it on a PC.
//

#ifndef BMC64_SCREEN_CAPTURE_NAME_H
#define BMC64_SCREEN_CAPTURE_NAME_H

#ifdef __cplusplus
extern "C" {
#endif

#define SCREEN_CAPTURE_LABEL_MAX 64
#define SCREEN_CAPTURE_NUMBER_WIDTH 6
#define SCREEN_CAPTURE_NUMBER_MAX 999999U
// NNNNNN-label.png and its NUL.
#define SCREEN_CAPTURE_FILENAME_MAX \
  (SCREEN_CAPTURE_NUMBER_WIDTH + 1 + SCREEN_CAPTURE_LABEL_MAX + 4)

// Lower case letters and digits from the filename in path (no folders or
// extension), with one '-' for each run of anything else. fallback (at most
// SCREEN_CAPTURE_LABEL_MAX - 1 characters) when path is NULL or gives none.
void screen_capture_label(const char *path, const char *fallback,
                          char label[SCREEN_CAPTURE_LABEL_MAX]);

// The number of a name in the NNNNNN-label.png convention; zero for any other
// name.
unsigned screen_capture_number(const char *name);

#ifdef __cplusplus
}
#endif

#endif
