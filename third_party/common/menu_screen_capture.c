/*
 * menu_screen_capture.c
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

#include "menu_screen_capture.h"

#include <stdio.h>
#include <string.h>

// RASPI includes
#include "circle.h"
#include "emux_api.h"
#include "menu.h"
#include "overlay.h"

#define MESSAGE_SECONDS 3
// Longest message shown; a longer filename loses the middle of its label.
#define MESSAGE_CHARS 40

// The folder under /screencaptures (the machine's folder on the card) and
// the label when no media is attached.
static void machine_names(const char **folder, const char **fallback) {
  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_C128:
    *folder = "C128";
    *fallback = "c128";
    break;
  case BMC64_MACHINE_CLASS_VIC20:
    *folder = "VIC20";
    *fallback = "vic20";
    break;
  case BMC64_MACHINE_CLASS_PLUS4:
  case BMC64_MACHINE_CLASS_PLUS4EMU:
    *folder = "PLUS4";
    *fallback = "plus4";
    break;
  case BMC64_MACHINE_CLASS_PET:
    *folder = "PET";
    *fallback = "pet";
    break;
  case BMC64_MACHINE_CLASS_C64:
  default:
    *folder = "C64";
    *fallback = "c64";
    break;
  }
}

// The cartridge, else the disk in drive 8, else the tape.
static const char *media_name(void) {
  const char *name = emux_get_cart_name();
  if (name == NULL || name[0] == '\0') {
    name = emux_get_disk_name(8);
  }
  if (name == NULL || name[0] == '\0') {
    name = emux_get_tape_name();
  }
  return name;
}

static void show_result(int saved, const char *path) {
  char text[MESSAGE_CHARS + 1];
  if (!saved) {
    overlay_show_message_for("Screen capture failed", MESSAGE_SECONDS);
    return;
  }
  const char *name = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
  int len = snprintf(text, sizeof(text), "Saved: %s", name);
  if (len > MESSAGE_CHARS) {
    // Keep the number and the end: "Saved: 000012-long-ga...name.png".
    const char *end = name + strlen(name) - 12;
    snprintf(text + MESSAGE_CHARS - 15, 16, "...%s", end);
  }
  overlay_show_message_for(text, MESSAGE_SECONDS);
}

int menu_screen_capture(char path[SCREEN_CAPTURE_PATH_MAX]) {
  char saved_path[SCREEN_CAPTURE_PATH_MAX];
  char label[SCREEN_CAPTURE_LABEL_MAX];
  const char *folder;
  const char *fallback;

  machine_names(&folder, &fallback);
  screen_capture_label(media_name(), fallback, label);
  int saved = screen_capture_save(menu_active_display_layer(), folder, label,
                                  saved_path);
  show_result(saved, saved_path);
  if (saved && path != NULL) {
    strcpy(path, saved_path);
  }
  return saved;
}

void menu_screen_capture_poll(void) {
  if (screen_capture_take_request()) {
    char path[SCREEN_CAPTURE_PATH_MAX];
    int saved = menu_screen_capture(path);
    screen_capture_finish_request(saved, path);
  }
}
