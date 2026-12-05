//
// screen_capture.c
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
// See screen_capture.h.
//

#include "screen_capture.h"

#include <png.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../sdcard/sd_fs.h"
#include "circle.h"
#include "emux_api.h"

#define CAPTURE_LOG "screen capture: "

// ---- Web UI requests ------------------------------------------------------

enum {
  CAPTURE_IDLE, CAPTURE_QUEUED, CAPTURE_SAVING, CAPTURE_SAVED,
  CAPTURE_FAILED, CAPTURE_ABANDONED
};

// The web UI and the emulator main loop can run on different cores.
static int web_capture_state;
static char web_capture_path[SCREEN_CAPTURE_PATH_MAX];

static int change_capture_state(int from, int to) {
  return __atomic_compare_exchange_n(&web_capture_state, &from, to, 0,
                                     __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
}

int screen_capture_request(void) {
  return change_capture_state(CAPTURE_IDLE, CAPTURE_QUEUED);
}

enum screen_capture_result screen_capture_collect(
    char path[SCREEN_CAPTURE_PATH_MAX], int timeout) {
  for (;;) {
    int state = __atomic_load_n(&web_capture_state, __ATOMIC_ACQUIRE);
    if (state == CAPTURE_SAVED || state == CAPTURE_FAILED) {
      if (state == CAPTURE_SAVED) {
        strcpy(path, web_capture_path);
      }
      __atomic_store_n(&web_capture_state, CAPTURE_IDLE, __ATOMIC_RELEASE);
      return state == CAPTURE_SAVED ? SCREEN_CAPTURE_SAVED
                                    : SCREEN_CAPTURE_FAILED;
    }
    if (!timeout) {
      return SCREEN_CAPTURE_PENDING;
    }
    // Give up: a request not yet taken is withdrawn, and one being saved
    // is left for screen_capture_finish_request to drop.
    if (state == CAPTURE_IDLE || state == CAPTURE_ABANDONED ||
        (state == CAPTURE_QUEUED &&
         change_capture_state(state, CAPTURE_IDLE)) ||
        (state == CAPTURE_SAVING &&
         change_capture_state(state, CAPTURE_ABANDONED))) {
      return SCREEN_CAPTURE_TIMED_OUT;
    }
  }
}

int screen_capture_take_request(void) {
  return change_capture_state(CAPTURE_QUEUED, CAPTURE_SAVING);
}

void screen_capture_finish_request(int saved, const char *path) {
  if (saved) {
    snprintf(web_capture_path, sizeof(web_capture_path), "%s", path);
  }
  if (!change_capture_state(CAPTURE_SAVING,
                            saved ? CAPTURE_SAVED : CAPTURE_FAILED)) {
    // The web UI gave up waiting.
    __atomic_store_n(&web_capture_state, CAPTURE_IDLE, __ATOMIC_RELEASE);
  }
}

// ---- Numbering ------------------------------------------------------------

struct highest_number {
  unsigned highest;
};

static int note_number(void *ctx, const sd_info *info) {
  struct highest_number *h = (struct highest_number *)ctx;
  if (!info->is_dir) {
    unsigned number = screen_capture_number(info->name);
    if (number > h->highest) {
      h->highest = number;
    }
  }
  return 0;
}

// The number after the highest in dir, or 0 if it can't be read.
static unsigned next_screen_capture_number(const char *dir) {
  struct highest_number h = {0};
  int rc = sd_list_info(dir, note_number, &h);
  if (rc != SD_OK) {
    printf(CAPTURE_LOG "cannot read folder %s (%d)\n", dir, rc);
    return 0;
  }
  return h.highest + 1;
}

// ---- PNG ------------------------------------------------------------------

static void png_write_sd(png_structp png, png_bytep data, png_size_t length) {
  if (sd_write((sd_file *)png_get_io_ptr(png), data, (unsigned)length) !=
      SD_OK) {
    png_error(png, "write failed");
  }
}

static void png_flush_sd(png_structp png) {
  (void)png;
}

static void png_report(png_structp png, png_const_charp message) {
  (void)png;
  printf(CAPTURE_LOG "%s\n", message);
}

static void png_report_error(png_structp png, png_const_charp message) {
  png_report(png, message);
  png_longjmp(png, 1);
}

// Writes width x height pixels to file: bytes_per_pixel 1 is palette
// indices (palette from the emulator), 2 is RGB565.
static int write_png(sd_file *file, int layer, const uint8_t *pixels,
                     int pitch, int bytes_per_pixel, int width, int height) {
  png_structp png;
  png_infop info;
  png_color palette[256];
  // Changed after setjmp and used after a longjmp back to it.
  uint8_t *volatile row = NULL;
  int x, y;

  if (bytes_per_pixel == 1) {
    uint8_t rgb[256 * 3];
    int entries = emux_get_display_palette(layer, rgb, 256);
    int used = 0;
    if (entries <= 0) {
      printf(CAPTURE_LOG "no palette for layer %d\n", layer);
      return 0;
    }
    // Every index in the picture needs a palette entry.
    for (y = 0; y < height; ++y) {
      for (x = 0; x < width; ++x) {
        if (pixels[y * pitch + x] >= used) {
          used = pixels[y * pitch + x] + 1;
        }
      }
    }
    if (used < entries) {
      used = entries;
    }
    for (x = 0; x < used; ++x) {
      palette[x].red = x < entries ? rgb[3 * x] : 0;
      palette[x].green = x < entries ? rgb[3 * x + 1] : 0;
      palette[x].blue = x < entries ? rgb[3 * x + 2] : 0;
    }
    entries = used;

    png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL,
                                  png_report_error, png_report);
    if (png == NULL) {
      return 0;
    }
    info = png_create_info_struct(png);
    if (info == NULL || setjmp(png_jmpbuf(png))) {
      png_destroy_write_struct(&png, &info);
      return 0;
    }
    png_set_write_fn(png, file, png_write_sd, png_flush_sd);
    png_set_IHDR(png, info, width, height, 8, PNG_COLOR_TYPE_PALETTE,
                 PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT,
                 PNG_FILTER_TYPE_DEFAULT);
    png_set_PLTE(png, info, palette, entries);
  } else {
    png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL,
                                  png_report_error, png_report);
    if (png == NULL) {
      return 0;
    }
    info = png_create_info_struct(png);
    if (info == NULL || setjmp(png_jmpbuf(png))) {
      free(row);
      png_destroy_write_struct(&png, &info);
      return 0;
    }
    row = (uint8_t *)malloc((size_t)width * 3);
    if (row == NULL) {
      png_error(png, "out of memory");
    }
    png_set_write_fn(png, file, png_write_sd, png_flush_sd);
    png_set_IHDR(png, info, width, height, 8, PNG_COLOR_TYPE_RGB,
                 PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT,
                 PNG_FILTER_TYPE_DEFAULT);
  }

  // Quick to make: emulation stops while it is written.
  png_set_filter(png, PNG_FILTER_TYPE_BASE,
                 bytes_per_pixel == 1 ? PNG_NO_FILTERS : PNG_FILTER_SUB);
  png_set_compression_level(png, 3);
  png_write_info(png, info);
  for (y = 0; y < height; ++y) {
    const uint8_t *line = pixels + y * pitch;
    if (bytes_per_pixel == 1) {
      png_write_row(png, (png_const_bytep)line);
    } else {
      const uint16_t *in = (const uint16_t *)line;
      for (x = 0; x < width; ++x) {
        unsigned c = in[x];
        unsigned r = (c >> 11) & 0x1f, g = (c >> 5) & 0x3f, b = c & 0x1f;
        row[3 * x] = (uint8_t)((r << 3) | (r >> 2));
        row[3 * x + 1] = (uint8_t)((g << 2) | (g >> 4));
        row[3 * x + 2] = (uint8_t)((b << 3) | (b >> 2));
      }
      png_write_row(png, row);
    }
  }
  png_write_end(png, NULL);
  free(row);
  png_destroy_write_struct(&png, &info);
  return 1;
}

// ---- Saving ---------------------------------------------------------------

int screen_capture_save(int layer, const char *machine, const char *label,
                        char path[SCREEN_CAPTURE_PATH_MAX]) {
  static unsigned next_number;
  static char numbered_dir[SCREEN_CAPTURE_PATH_MAX];
  char dir[SCREEN_CAPTURE_PATH_MAX];
  char name[SCREEN_CAPTURE_FILENAME_MAX];
  const uint8_t *pixels;
  int pitch, bytes_per_pixel, width, height;
  sd_file *file;
  int written, closed;

  if (!circle_get_frame_fbl(layer, &pixels, &pitch, &bytes_per_pixel,
                            &width, &height)) {
    printf(CAPTURE_LOG "no picture on layer %d\n", layer);
    return 0;
  }

  snprintf(dir, sizeof(dir), "%s/%s", SCREEN_CAPTURE_DIR, machine);
  if (sd_mkdir(SCREEN_CAPTURE_DIR) != SD_OK || sd_mkdir(dir) != SD_OK) {
    printf(CAPTURE_LOG "cannot create folder %s\n", dir);
    return 0;
  }
  if (next_number == 0 || strcmp(numbered_dir, dir) != 0) {
    next_number = next_screen_capture_number(dir);
    if (next_number == 0) {
      return 0;
    }
    strcpy(numbered_dir, dir);
  }
  for (;;) {
    if (next_number > SCREEN_CAPTURE_NUMBER_MAX) {
      printf(CAPTURE_LOG "numbering exhausted in %s\n", dir);
      return 0;
    }
    snprintf(name, SCREEN_CAPTURE_FILENAME_MAX, "%0*u-%s.png",
             SCREEN_CAPTURE_NUMBER_WIDTH, next_number, label);
    snprintf(path, SCREEN_CAPTURE_PATH_MAX, "%s/%s", dir, name);
    file = sd_open(path, SD_CREATE);
    if (file != NULL) {
      break;
    }
    // A file of that name already (copied there, say): try the next.
    if (sd_stat(path, NULL, NULL) != SD_OK) {
      printf(CAPTURE_LOG "cannot create %s\n", path);
      return 0;
    }
    ++next_number;
  }

  written = write_png(file, layer, pixels, pitch, bytes_per_pixel, width,
                      height);
  closed = sd_close(file);
  if (closed != SD_OK) {
    printf(CAPTURE_LOG "cannot close %s (%d)\n", path, closed);
  }
  if (written && closed == SD_OK) {
    ++next_number;
    printf(CAPTURE_LOG "saved %s (%dx%d)\n", path, width, height);
    return 1;
  }
  printf(CAPTURE_LOG "cannot write %s\n", path);
  if (sd_unlink(path) != SD_OK) {
    printf(CAPTURE_LOG "cannot remove incomplete %s\n", path);
  }
  return 0;
}
