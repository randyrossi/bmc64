//
// screen_capture_name_test.c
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
// Tests of the screen capture labels and sequence numbers
// (src/screen_capture/screen_capture_name.c), from BMA800XL, adapted for
// BMC64.
//

#include <stdio.h>
#include <string.h>

#include "screen_capture_name.h"

int main(void) {
  static const struct {
    const char *path;
    const char *expected;
  } cases[] = {
      {"USB:/C64 Stash/Impossible Mission (1984) [!].crt", "impossible-mission-1984"},
      {"SD:SUPER   GAME__2.D64", "super-game-2"},
      {"C:\\games\\super.game-2.t64", "super-game-2"},
      {"/disk/Games/  ~~Demo!!  ", "demo"},
      {"../some/path/___.d64", "c64"},
      {"SD:/empty/", "c64"},
      {NULL, "c64"},
      {"\xc3\x85" "Zone.d64", "zone"},
  };
  static const struct {
    const char *name;
    unsigned expected;
  } numbers[] = {
      {"000042-impossible-mission.png", 42},
      {"999999-c64.PNG", 999999},
      {"c64-000001.png", 0},
      {"00001-c64.png", 0},
      {"1000000-c64.png", 0},
      {"000001-.png", 0},
      {"000001-c64.png.tmp", 0},
      {"000001", 0},
  };
  char label[SCREEN_CAPTURE_LABEL_MAX];
  char long_name[SCREEN_CAPTURE_LABEL_MAX + 8];
  char expected[SCREEN_CAPTURE_LABEL_MAX];
  size_t i;

  for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    screen_capture_label(cases[i].path, "c64", label);
    if (strcmp(label, cases[i].expected) != 0) {
      fprintf(stderr, "case %zu: expected '%s', got '%s'\n", i,
              cases[i].expected, label);
      return 1;
    }
  }

  screen_capture_label(NULL, "vic20", label);
  if (strcmp(label, "vic20") != 0) {
    fprintf(stderr, "expected the machine's fallback label, got '%s'\n",
            label);
    return 1;
  }

  memset(long_name, 'A', SCREEN_CAPTURE_LABEL_MAX - 2);
  strcpy(long_name + SCREEN_CAPTURE_LABEL_MAX - 2, " _b.prg");
  memset(expected, 'a', SCREEN_CAPTURE_LABEL_MAX - 2);
  expected[SCREEN_CAPTURE_LABEL_MAX - 2] = '\0';
  screen_capture_label(long_name, "c64", label);
  if (strcmp(label, expected) != 0) {
    fprintf(stderr,
            "expected a bounded label without a trailing separator, got '%s'\n",
            label);
    return 1;
  }

  for (i = 0; i < sizeof(numbers) / sizeof(numbers[0]); ++i) {
    unsigned number = screen_capture_number(numbers[i].name);
    if (number != numbers[i].expected) {
      fprintf(stderr, "%s: expected %u, got %u\n", numbers[i].name,
              numbers[i].expected, number);
      return 1;
    }
  }
  puts("PASS screen capture labels and sequence numbers");
  return 0;
}
