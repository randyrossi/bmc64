//
// screen_capture_name.c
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
// See screen_capture_name.h.
//

#include "screen_capture_name.h"

#include <stddef.h>
#include <string.h>
#include <strings.h>

void screen_capture_label(const char *path, const char *fallback,
                          char label[SCREEN_CAPTURE_LABEL_MAX]) {
  const char *base = path;
  const char *end;
  size_t len = 0;
  int separator = 0;

  if (path != NULL) {
    for (end = path; *end != '\0'; ++end) {
      if (*end == '/' || *end == '\\' || *end == ':') {
        base = end + 1;
      }
    }
    const char *extension = strrchr(base, '.');
    if (extension != NULL) {
      end = extension;
    }
    for (; base < end; ++base) {
      unsigned char c = *base;
      if (c >= 'A' && c <= 'Z') {
        c += 'a' - 'A';
      }
      if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) {
        separator = len != 0;
        continue;
      }
      if (len + separator + 1 >= SCREEN_CAPTURE_LABEL_MAX) {
        break;
      }
      if (separator) {
        label[len++] = '-';
      }
      label[len++] = c;
      separator = 0;
    }
  }
  if (len == 0) {
    strncpy(label, fallback, SCREEN_CAPTURE_LABEL_MAX - 1);
    label[SCREEN_CAPTURE_LABEL_MAX - 1] = '\0';
  } else {
    label[len] = '\0';
  }
}

unsigned screen_capture_number(const char *name) {
  unsigned number = 0;
  int i;
  for (i = 0; i < SCREEN_CAPTURE_NUMBER_WIDTH; ++i) {
    if (*name < '0' || *name > '9') {
      return 0;
    }
    number = number * 10 + (*name++ - '0');
  }
  if (*name != '-') {
    return 0;
  }
  ++name;
  const char *extension = strrchr(name, '.');
  return extension != NULL && extension != name &&
                 strcasecmp(extension, ".png") == 0
             ? number
             : 0;
}
