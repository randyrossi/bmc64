/*
 * emu_api.h - emulator specific API functions
 *
 * Written by
 *  Randy Rossi <randy.rossi@gmail.com>
 *
 * This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA
 *  02111-1307  USA.
 *
 * Modifications Copyright (C) 2026 aminch <https://github.com/aminch>
 * Modified for BMC64: network menu, IDE64 and modem addresses, REU image,
 * keymaps, profiles, autostart browser.
 *
 */

// API between common code and emulator specific impl

#ifndef RASPI_EMUX_API_H_
#define RASPI_EMUX_API_H_

#include <stdio.h>
#include <stdint.h>

#include "ui.h"

extern const uint8_t ascii_to_petscii[256];

typedef enum {
  BMC64_MACHINE_CLASS_UNKNOWN,
  BMC64_MACHINE_CLASS_VIC20,
  BMC64_MACHINE_CLASS_C64,
  BMC64_MACHINE_CLASS_C128,
  BMC64_MACHINE_CLASS_PLUS4,
  BMC64_MACHINE_CLASS_PLUS4EMU,
  BMC64_MACHINE_CLASS_PET,
} BMC64MachineClass;

typedef enum {
  EMUX_TAPE_STOP,
  EMUX_TAPE_PLAY,
  EMUX_TAPE_RECORD,
  EMUX_TAPE_REWIND,
  EMUX_TAPE_FASTFORWARD,
  EMUX_TAPE_RESET,
  EMUX_TAPE_ZERO,
} EmuxTapeCmd;

// For file type dialogs. Determines what dir we start in. Used
// as index into default_dir_names and current_dir_names in menu.c
#define NUM_DIR_TYPES 7
typedef enum {
   DIR_ROOT,
   DIR_DISKS,
   DIR_TAPES,
   DIR_CARTS,
   DIR_SNAPS,
   DIR_ROMS,
   DIR_IEC,
} DirType;

typedef enum {
  Setting_C128ColumnKey,
  Setting_Datasette,
  Setting_DatasetteResetWithCPU,
  Setting_DriveNParallelCable,
  Setting_DriveNCMDHDMode,
  Setting_DriveNType,
  Setting_DriveSoundEmulation,
  Setting_DriveSoundEmulationVolume,
  Setting_FileSystemDeviceN,
  Setting_IECDeviceN,
  Setting_Mouse,
  Setting_RAMBlock0, // Vic20
  Setting_RAMBlock1, // Vic20
  Setting_RAMBlock2, // Vic20
  Setting_RAMBlock3, // Vic20
  Setting_RAMBlock5, // Vic20
  Setting_SidWriteAccess, // Plus4Emu
  Setting_SidDigiblaster, // Plus4Emu
  Setting_WarpMode,
  Setting_VideoSize, // PET
  Setting_VideoFilter,
  Setting_AutostartWarp,
  Setting_KeyboardType, // PET
} IntSetting;

typedef enum {
  Setting_FSDeviceNDir,
} StringSetting;

// Types of queued joystick events for calls into emulator API
#define PENDING_EMU_JOY_TYPE_ABSOLUTE 0
#define PENDING_EMU_JOY_TYPE_AND 1
#define PENDING_EMU_JOY_TYPE_OR 2

struct pending_emu_key_s {
  int head;
  int tail;
  long key[16];
  int pressed[16];
  int mod[16];
};

struct pending_emu_joy_s {
  int head;
  int tail;
  int value[128];
  int port[128];
  int type[128];
  int device[128];
};

extern struct pending_emu_key_s pending_emu_key;
extern struct pending_emu_joy_s pending_emu_joy;

typedef char*(*fullpath_func)(DirType dir_type, char *name);

struct CanvasState {
  //struct video_canvas_s *canvas;
  int palette_index;
  // Just the gfx area (no border)
  int gfx_w;
  int gfx_h;
  int max_stretch_h;

  // Negative border area available for padding in pixels.
  int max_padding_w;
  int max_padding_h;

  // How much border is available in pixels.
  int max_border_w;
  int max_border_h;

  // How much of the border we want to see. Comes from
  // the menu items.
  int border_w;
  int border_h;

  int src_off_x;
  int src_off_y;
  // The total visiible pixels in each dimension
  int vis_w;
  int vis_h;
  // For our src region
  int top;
  int left;

  // Where does the status overlay show up?
  int overlay_x;
  int overlay_y;

  int extra_offscreen_border_left;
  int extra_offscreen_border_right;
  int first_displayed_line;
  int last_displayed_line;

  int fb_width;
  int fb_height;

  // For CRT effect, set to 2. This doubles the height of
  // the frame buffer so we can 'skip' every other line.
  // Not loaded from settings. It's set by the machine if
  // it wants to support this.  Currently only PET does.
  int raster_skip;
};

// One struct for each display (can be 2 for C128)
extern struct CanvasState canvas_state[2];

struct vkbd_key {
  int x;
  int y;
  int w;
  int h;
  int row;
  int col;
  int layout_row;
  int layout_col;
  int toggle;
  int code;
  int shift_code;
  int comm_code;
  int up;
  int down;
  int left;
  int right;
  int state;
};

// special code values for keys
#define VKBD_KEY_HOME -2
#define VKBD_DEL -3
#define VKBD_F1 -4
#define VKBD_F3 -6
#define VKBD_F5 -8
#define VKBD_F7 -10
#define VKBD_CNTRL -12
#define VKBD_RESTORE -13
#define VKBD_RUNSTOP -14
#define VKBD_SHIFTLOCK -15
#define VKBD_RETURN -16
#define VKBD_COMMODORE -17
#define VKBD_LSHIFT -18
#define VKBD_RSHIFT -19
#define VKBD_CURSDOWN -20
#define VKBD_CURSRIGHT -21
#define VKBD_SPACE -22
#define VKBD_CLR -23
#define VKBD_INS -24
#define VKBD_ESC -25
#define VKBD_CURSUP -26
#define VKBD_CURSLEFT -27

typedef struct vkbd_key* vkbd_key_array;

// NOTE: For Plus4 vic == ted
extern int emux_machine_class;
extern int vic_showing;
extern int vdc_showing;
extern int vic_enabled;
extern int vdc_enabled;

#define VIC_INDEX 0
#define VDC_INDEX 1

// Pause emulator main loop and run our ui loop. 
void emux_trap_main_loop_ui(void);

void emux_trap_main_loop(void (*trap_func)(uint16_t, void *data), void* data);

// Press/release key by row/col in keyboard matrix.
void emux_kbd_set_latch_keyarr(int row, int col, int value);

// Attach a disk image to a drive
// Return negative on error.
int emux_attach_disk_image(int unit, char *filename);

// Detach a disk drive image or mounted file system.
void emux_detach_disk(int unit);

// The path of the disk image attached to a drive (8-11), as it was
// attached, or NULL if none (an IEC folder is not an image). Main loop only.
const char *emux_get_disk_name(int unit);

// Attach a tape image
// Return negative on error.
int emux_attach_tape_image(char *filename);

// Detach a tape image.
void emux_detach_tape(void);

// The path of the attached tape image, or NULL if none. Main loop only.
const char *emux_get_tape_name(void);

// Attach a cart image
// Return negative on error.
int emux_attach_cart(int bank, char *filename);

// Make current attached cartridge the default
void emux_set_cart_default(void);

// Detach a cart image. Bank 0 detaches every cartridge.
void emux_detach_cart(int bank);

// The path of the attached cartridge image (the first, where a machine has
// several slots), or NULL if none, or if this machine can't say. Main loop
// only.
const char *emux_get_cart_name(void);

// The display palette (after the color settings) of an indexed FB_LAYER_*
// layer as RGB triplets, for screen captures. Returns the number of entries
// written (at most max_entries), or -1 if the layer has no palette.
int emux_get_display_palette(int layer, uint8_t *rgb, int max_entries);

// Reset machine
void emux_reset(int isSoft);

// Save state of machine
int emux_save_state(char *filename);

// Restore state of machine
int emux_load_state(char *filename);

// Change tape drive state
int emux_tape_control(int cmd);

// Enable the cartridge OSD popup
void emux_show_cart_osd_menu(void);

// Caluculate cycles per second timing for this machine
unsigned long emux_calculate_timing(double fps);

// Calculate fps given cycles per second
double emux_calculate_fps(void);

// Peripheral display status updates
void emux_enable_drive_status(int state, int *drive_led_color);
void emux_display_drive_led(int drive, unsigned int pwm1, unsigned int pwm2);
void emux_display_tape_counter(int counter);
void emux_display_tape_control_status(int control);
void emux_display_tape_motor_status(int motor);

// Autostart a file
int emux_autostart_file(char* filename);

// One line of a disk or tape image's directory, as screen codes for the
// machine's character ROM (bit 7 set: reversed), like LOAD"$",8 shows it.
#define EMUX_IMAGE_LINE_MAX 34
struct emux_image_line {
  uint8_t text[EMUX_IMAGE_LINE_MAX];
  int length;
  // 1-based file number for emux_autostart_image_file(), or 0 when the
  // line is not a program (header, blocks free, SEQ, DEL...).
  int program;
};

// Reads the directory of a disk or tape image: the header, one line per
// file, then blocks free. Returns the number of lines (at most max_lines),
// or -1 if the file is not a disk or tape image or the machine can't list
// images.
int emux_read_image_contents(const char *path, struct emux_image_line *lines,
                             int max_lines);

// Autostart file number program (as above) of a disk or tape image.
// Returns negative on error.
int emux_autostart_image_file(char *path, int program);

// Show change model menu
void emux_drive_change_model(int unit);

void emux_add_drive_option(struct menu_item* parent, int drive);

void emux_add_keyboard_options(struct menu_item* parent);

// Create an empty disk image
void emux_create_disk(struct menu_item* item, fullpath_func f_fullpath);

// Create an empty tape image
void emux_create_tape(struct menu_item* item, fullpath_func f_fullpath);

// Set the joy port device to JOYDEV_*
void emux_set_joy_port_device(int port_num, int dev_id);

void emux_set_joy_pot_x(int port, int value);
void emux_set_joy_pot_y(int port, int value);

void emux_add_tape_options(struct menu_item* parent);
void emux_add_sound_options(struct menu_item* parent);

void emux_video_color_setting_changed(int display_num);

void emux_set_color_brightness(int display_num, int value);
void emux_set_color_contrast(int display_num, int value);
void emux_set_color_gamma(int display_num, int value);
void emux_set_color_tint(int display_num, int value);
void emux_set_color_saturation(int display_num, int value);

int emux_get_color_brightness(int display_num);
int emux_get_color_contrast(int display_num);
int emux_get_color_gamma(int display_num);
int emux_get_color_tint(int display_num);
int emux_get_color_saturation(int display_num);

void emux_set_video_cache(int value);
void emux_set_hw_scale(int value);

struct menu_item* emux_add_palette_options(int menu_id,
                                           struct menu_item* parent);
void emux_add_machine_options(struct menu_item* parent);
struct menu_item* emux_add_cartridge_options(struct menu_item* parent);

void emux_set_warp(int warp);

void emux_apply_video_adjustments(int layer, int hcenter, int vcenter,
                                  int hborder, int vborder,
                                  double hstretch, double vstretch,
                                  int hintstr, int vintstr,
                                  int use_hintstr, int use_vintstr,
                                  double lpad, double rpad,
                                  double tpad, double bpad, int zlayer);

// Select a palette index for the given display number.
// (For indexed displays only)
void emux_change_palette(int display_num, int palette_index);

// Set joystick latch value for port and device.
// Safe to call from ISR
// type is PENDING_EMU_JOY_*
// device is JOYDEV_*
void emux_joy_interrupt(int type, int port, int device, int value);

// Set key latch value for a keycode
// Safe to call from ISR
enum {
  EMUX_KEY_MOD_LSHIFT = 1 << 0,
  EMUX_KEY_MOD_RSHIFT = 1 << 1,
  EMUX_KEY_MOD_LCTRL = 1 << 2,
  EMUX_KEY_MOD_RCTRL = 1 << 3,
  EMUX_KEY_MOD_LALT = 1 << 4,
  EMUX_KEY_MOD_RALT = 1 << 5
};
void emux_key_interrupt(long key, int pressed);
void emux_key_interrupt_mod(long key, int pressed, int mod);
void emux_key_interrupt_locked(long key, int pressed);

vkbd_key_array emux_get_vkbd(void);
int emux_get_vkbd_width(void);
int emux_get_vkbd_height(void);
int emux_get_vkbd_size(void);

// Handles one of the MENU_*_FILE rom change events from the menu
void emux_handle_rom_change(struct menu_item* item, fullpath_func f_fullpath);
int emux_handle_ide64_image_change(int device, const char *path);
int emux_handle_reu_image_change(const char *path);
void emux_reu_image_loaded(int size_kb);
int emux_save_reu_image(const char *path);

// Sets the directory for IEC emulation.
void emux_set_iec_dir(int unit, char* dir);

// Set a setting integer value.
void emux_set_int(IntSetting setting, int value);
void emux_set_int_1(IntSetting setting, int value, int param);
void emux_get_int(IntSetting setting, int* dest);
void emux_get_int_1(IntSetting setting, int* dest, int param);
void emux_get_string_1(StringSetting setting, const char** dest, int param);

// Persist all settings. vice_ini_path is the VICE settings file to write;
// NULL means the one the emulator started with. Emulators without a VICE
// settings file ignore it.
int emux_save_settings(const char *vice_ini_path);

// Report a completed BMC64 settings-file write.
void emux_log_settings_file(const char *filename);

void emux_ensure_video(void);

// VICE specific cart attach func.
void emux_vice_easy_flash(void);

void emu_pause_trap(uint16_t addr, void *data);

// Return 1 to indicate item was handled, 0 otherwise
int emux_handle_menu_change(struct menu_item* item);

// Loads the keymap for a keyboard preset (new keyboard path only).
// Returns 0 on success, or -1 and keeps the previous keymap.
struct KeyboardPreset;
int emux_set_keyboard_preset(const struct KeyboardPreset *preset);
int emux_handle_quick_func(int button_func, fullpath_func fullpath);

// Restore emulator specific settings that are set via emux_get_*/emux_set_*.
void emux_load_additional_settings(void);

// Handle setting loaded from settings file. Return 1 if handled.
int emux_handle_loaded_setting(char *name, char* value_str, int value);

// Persist emulator specific settings. Added to given open file pointer.
void emux_save_additional_settings(FILE *fp);

void emux_load_settings_done(void);

void emux_get_default_color_setting(int *brightness, int *contrast, int *gamma, int *tint, int *saturation);

int is_ntsc();
int is_composite();
int allow_shader();

void emux_add_userport_joys(struct menu_item* parent);

void emux_geometry_changed(int layer);

// Indicates the framebuffer (fbl) has changed size and other canvas_state
// parameters may have changed as well.  May cause a call to geometry change.
// Video settings needs to be applied.
void emux_frame_buffer_changed(int layer);

#endif
