/*
 * circle.h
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
 * Modified for BMC64: networking and modem, web UI, profiles, performance
 * tests, Caps Lock LED, power menu.
 *
 */

#ifndef EMU_COMMON_H
#define EMU_COMMON_H

// This is an interface layer describing both functions
// the kernel needs to invoke on the emulator and for the
// emulator to use some facilities provided by the kernel.

#include <sys/types.h>
#include <stdint.h>

#define MIN(a,b) \
   ({ __typeof__ (a) _a = (a); \
       __typeof__ (b) _b = (b); \
     _a < _b ? _a : _b; })

#define MAX(a,b) \
   ({ __typeof__ (a) _a = (a); \
       __typeof__ (b) _b = (b); \
     _a > _b ? _a : _b; })

#define MAX_USB_DEVICES 4
#define MAX_JOY_PORTS 4

#define NUM_GPIO_PINS 23

// enable_gpio_machine_signal in cmdline.txt: what GPIO 9, 10 and 11 show
// about the running machine (third_party/common/machine_signal.c).
#define GPIO_MACHINE_SIGNAL_OFF 0
#define GPIO_MACHINE_SIGNAL_CODE 1
#define GPIO_MACHINE_SIGNAL_LED_HIGH 2
#define GPIO_MACHINE_SIGNAL_LED_LOW 3

#define MACHINE_TIMING_NTSC_HDMI 0
#define MACHINE_TIMING_PAL_HDMI 1
#define MACHINE_TIMING_NTSC_COMPOSITE 2
#define MACHINE_TIMING_PAL_COMPOSITE 3
#define MACHINE_TIMING_PAL_CUSTOM_HDMI 4
#define MACHINE_TIMING_NTSC_CUSTOM_HDMI 5
#define MACHINE_TIMING_NTSC_DPI 6
#define MACHINE_TIMING_PAL_DPI 7
#define MACHINE_TIMING_PAL_CUSTOM_DPI 8
#define MACHINE_TIMING_NTSC_CUSTOM_DPI 9

#define FB_NUM_LAYERS   4
#define FB_LAYER_VIC    0
#define FB_LAYER_VDC    1
#define FB_LAYER_STATUS 2
#define FB_LAYER_UI     3

#define USB_PREF_ANALOG 0
#define USB_PREF_HAT 1
#define USB_PREF_HAT_AND_PADDLES 2

// NOTE: BTN_ASSIGN_* are used as indices into choice
// arrays.
#define BTN_ASSIGN_UNDEF 0
#define BTN_ASSIGN_FIRE 1
#define BTN_ASSIGN_MENU 2
#define BTN_ASSIGN_WARP 3
#define BTN_ASSIGN_STATUS_TOGGLE 4
#define BTN_ASSIGN_SWAP_PORTS 5

// Directions and POTs are not available for hotkeys, only buttons
#define BTN_ASSIGN_UP 6
#define BTN_ASSIGN_DOWN 7
#define BTN_ASSIGN_LEFT 8
#define BTN_ASSIGN_RIGHT 9
#define BTN_ASSIGN_POTX 10
#define BTN_ASSIGN_POTY 11

// Back to functions available to anything
#define BTN_ASSIGN_TAPE_MENU 12
#define BTN_ASSIGN_CART_MENU 13
#define BTN_ASSIGN_CART_FREEZE 14
#define BTN_ASSIGN_RESET_HARD 15
#define BTN_ASSIGN_RESET_SOFT 16

enum circle_network_status {
  CIRCLE_NETWORK_DISABLED,
  CIRCLE_NETWORK_ETHERNET_INITIALIZING,
  CIRCLE_NETWORK_ETHERNET_WAITING_FOR_DHCP,
  CIRCLE_NETWORK_ETHERNET_CONNECTED,
  CIRCLE_NETWORK_ETHERNET_UNAVAILABLE,
  CIRCLE_NETWORK_ETHERNET_INIT_FAILED,
  CIRCLE_NETWORK_WIFI_CONFIG_MISSING,
  CIRCLE_NETWORK_WIFI_DEVICE_INITIALIZING,
  CIRCLE_NETWORK_WIFI_DEVICE_INIT_FAILED,
  CIRCLE_NETWORK_WIFI_NETWORK_INIT_FAILED,
  CIRCLE_NETWORK_WIFI_WPA_INITIALIZING,
  CIRCLE_NETWORK_WIFI_WPA_INIT_FAILED,
  CIRCLE_NETWORK_WIFI_CONNECTING,
  CIRCLE_NETWORK_WIFI_CONNECTED,
  CIRCLE_NETWORK_WIFI_CONNECTION_TIMEOUT,
  CIRCLE_NETWORK_WIFI_UNAVAILABLE,
  CIRCLE_NETWORK_WIFI_DEVICE_NOT_INITIALIZED,
  CIRCLE_NETWORK_WIFI_UNSUPPORTED,
  CIRCLE_NETWORK_WIFI_FIRMWARE_MISSING,
  CIRCLE_NETWORK_STATUS_COUNT
};

#define CIRCLE_ACIA_NETWORK_ADDRESS_DEFAULT 0
// Address 0 is "Off": networking stays up (e.g. for the web UI) but the
// modem ACIA is kept out of I/O space so it cannot clash with cartridges.
#define CIRCLE_ACIA_NETWORK_ADDRESS_VALUES { 0, 0xd700, 0xde00, 0xdf00, 0xdf80 }
#define CIRCLE_ACIA_NETWORK_ADDRESS_LABELS { "Off", "D700", "DE00", "DF00", "DF80" }

// Returns nonzero and writes the current address when DHCP is bound.
int circle_get_network_ip_address(char *address, unsigned int address_size);
int circle_get_network_status(void);
// Nonzero once the Pi's clock has been set from the network (NTP).
int circle_network_time_synced(void);
typedef void circle_network_status_changed_handler_t(void);
void circle_set_network_status_changed_handler(
  circle_network_status_changed_handler_t *handler);
int circle_get_acia_network_enabled(void);
int circle_get_acia_network_address(void);
int circle_set_acia_network_address(int address);
int circle_set_acia_network_enabled(int enabled);
// Userport modem baud rate (VIC-20 only; 0 / failure elsewhere).
int circle_get_network_modem_baud(void);
int circle_set_network_modem_baud(int baud);
int circle_has_onboard_ethernet(void);
int circle_has_onboard_wifi(void);
int circle_wifi_is_running(void);
int circle_connect_wifi(void);

#define MAX_WIFI_ACCESS_POINTS 32
struct wifi_access_point {
  char ssid[33];
  int signal;
  int secure;
};

int circle_scan_wifi_access_points(struct wifi_access_point *access_points,
                                   unsigned int max_access_points);

// More just for usb buttons
#define BTN_ASSIGN_RUN_STOP_BACK 17
#define BTN_ASSIGN_CUSTOM_KEY_1 18
#define BTN_ASSIGN_CUSTOM_KEY_2 19
#define BTN_ASSIGN_CUSTOM_KEY_3 20
#define BTN_ASSIGN_CUSTOM_KEY_4 21
#define BTN_ASSIGN_CUSTOM_KEY_5 22
#define BTN_ASSIGN_CUSTOM_KEY_6 23

// More to functions available to anything
#define BTN_ASSIGN_ACTIVE_DISPLAY 24
#define BTN_ASSIGN_PIP_LOCATION 25
#define BTN_ASSIGN_PIP_SWAP 26
#define BTN_ASSIGN_40_80_COLUMN 27
#define BTN_ASSIGN_VKBD_TOGGLE 28
#define BTN_ASSIGN_RESET_MENU 29
#define BTN_ASSIGN_FLUSH_DISK 30
#define BTN_ASSIGN_SCREEN_CAPTURE 31

// These are intermediate values not meant to
// be directly assigned to buttons. Never used as
// an index into anything.
#define BTN_ASSIGN_RESET_HARD2 916
#define BTN_ASSIGN_RESET_SOFT2 918

#define JOYDEV_NUM_JOYDEVS 23
#define JOYDEV_NONE 0
#define JOYDEV_NUMPAD 1
#define JOYDEV_KEYSET1 2
#define JOYDEV_KEYSET2 3
#define JOYDEV_ANALOG_0 4
#define JOYDEV_ANALOG_1 5
#define JOYDEV_ANALOG_2 6
#define JOYDEV_ANALOG_3 7
#define JOYDEV_ANALOG_4 8
#define JOYDEV_ANALOG_5 9
#define JOYDEV_DIGITAL_0 10
#define JOYDEV_DIGITAL_1 11
#define JOYDEV_USB_0 12
#define JOYDEV_USB_1 13
#define JOYDEV_GPIO_0 14
#define JOYDEV_GPIO_1 15
#define JOYDEV_CURS_SP 16
#define JOYDEV_NUMS_1 17
#define JOYDEV_NUMS_2 18
#define JOYDEV_CURS_LC 19
#define JOYDEV_MOUSE 20
#define JOYDEV_USB_2 21
#define JOYDEV_USB_3 22
#define JOYDEV_MOUSE_MICROMYS 23

#define GPIO_CONFIG_DISABLED -1
#define GPIO_CONFIG_NAV_JOY 0
#define GPIO_CONFIG_KYB_JOY 1
#define GPIO_CONFIG_WAVESHARE 2
#define GPIO_CONFIG_USERPORT 3
#define GPIO_CONFIG_CUSTOM 5

struct axis_config {
  int use;
  int neutral;
  int min;
  int max;
  int dir;
};

struct hat_config {
  int use;
  int dir[9]; // DIR_XX_INDEX
};

// We maintain two joystick devices that can moved
// to different ports.
struct joydev_config {
  // Which port does this device belong to?
  int port;
  int device;

  // Relevant for usb devices
  struct axis_config axes[4];
  struct hat_config hats[2];
};

extern struct joydev_config joydevs[MAX_JOY_PORTS];

extern int custom_gpio_pins[NUM_GPIO_PINS];

// Lower byte is BTN_ASSIGN_ constant. Upper byte can be bank or other arg.
extern unsigned int gpio_bindings[NUM_GPIO_PINS];


// -----------------------------------------------------------------------
// Functions called from emulator layer into kernel layer
// -----------------------------------------------------------------------
extern int circle_get_machine_timing();
// Restart the Pi, or halt it through the firmware (lowest power, display
// off, until power is cycled). Both write out the log file first and do
// not return. Disk images are the caller's job (menu_power.c).
extern void circle_reboot(void);
extern void circle_power_off(void);
extern void circle_sleep(long);
extern unsigned long circle_get_ticks();
extern void circle_yield();
extern void circle_check_gpio();
extern void circle_reset_gpio(int gpio_config);
extern int circle_alloc_fbl(int pixelmode, int layer, uint8_t **pixels,
                            int width, int height, int *pitch);
extern int circle_realloc_fbl(int layer, int shader);
extern void circle_free_fbl(int layer);
extern void circle_clear_fbl(int layer);
extern void circle_show_fbl(int layer);
extern void circle_hide_fbl(int layer);
extern void circle_frames_ready_fbl(int layer1, int layer2, int sync);
extern void circle_set_palette_fbl(int layer, uint8_t index, uint16_t rgb565);
extern void circle_set_palette32_fbl(int layer, uint8_t index, uint32_t argb);
extern void circle_update_palette_fbl(int layer);
extern void circle_set_stretch_fbl(int layer, double hstretch, double vstretch, int hintstr, int vintstr, int use_hintstr, int use_vintstr);
extern void circle_set_src_rect_fbl(int layer, int x, int y, int w, int h);
// The layer's picture before scaling (its source region), for screen
// captures. Returns 0 if the layer has none.
extern int circle_get_frame_fbl(int layer, const uint8_t **pixels, int *pitch,
                                int *bytes_per_pixel, int *width, int *height);
extern void circle_set_center_offset(int layer, int cx, int cy);
extern void circle_set_valign_fbl(int layer, int align, int padding);
extern void circle_set_halign_fbl(int layer, int align, int padding);
extern void circle_set_padding_fbl(int layer, double lpad, double rpad,
                                   double tpad, double bpad);
extern void circle_set_zlayer_fbl(int layer, int zlayer);
extern int circle_get_zlayer_fbl(int layer);
extern void circle_lock_acquire();
extern void circle_lock_release();
extern void circle_boot_complete();
extern void circle_find_usb(int (*usb)[3]);
extern int circle_mount_usb(int usb);
extern int circle_unmount_usb(int usb);
extern int circle_usb_stick_ready(int usb);

#ifdef BMC64_IO_STATS
// Storage I/O measurement (see third_party/common/io_stats.h).
// circle_io_stats_dump prints the accumulated counters to the log/serial.
// circle_io_benchmark runs a raw-device + FatFs read timing test and logs
// the result; it blocks core 0 for ~1-2 seconds while the emulator keeps
// running on core 1.
extern void circle_io_stats_dump(void);
extern void circle_io_benchmark(void);
#endif

#ifdef BMC64_PERF_STATS
// Frame/audio performance measurement (see third_party/common/perf_stats.h).
// Reads SoC temperature (millidegrees C, 0 if unavailable), the firmware
// get_throttled bitmask and the current ARM clock (Hz). Mailbox calls, so only
// from the reporting context (core 0), never from an emulator-core hook.
extern void circle_perf_get_env(int *temp_millic, unsigned *throttled,
                                unsigned *arm_hz);
#endif

extern void circle_set_volume(int value);
extern int circle_get_model();
extern unsigned circle_get_arm_clock();
extern int circle_gpio_enabled();
extern int circle_gpio_outputs_enabled();
// The enable_gpio_machine_signal mode (GPIO_MACHINE_SIGNAL_*), OFF when DPI
// is enabled.
extern int circle_gpio_machine_signal();
// Drive GPIO 9, 10 and 11 with bits 0, 1 and 2 of BITS. Has no effect when
// circle_gpio_machine_signal() is OFF.
extern void circle_set_machine_signal(int bits);

extern int circle_sound_init(const char *param, int *speed, int *fragsize,
                        int *fragnr, int *channels);
extern int circle_sound_write(int16_t *pbuf, size_t nr);
extern void circle_sound_close(void);
extern int circle_sound_suspend(void);
extern int circle_sound_resume(void);
extern int circle_sound_bufferspace(void);

extern uint8_t circle_get_userport_ddr(void);
extern uint8_t circle_get_userport(void);
extern void circle_set_userport(uint8_t value);
extern void circle_kernel_core_init_complete(int core);
extern void circle_get_fbl_dimensions(int layer,
                                      int *display_w, int *display_h,
                                      int *fb_w, int *fb_h,
                                      int *src_w, int *src_h,
                                      int *dst_w, int *dst_h);
extern void circle_get_scaling_params(int display,
                                      int *fbw, int *fbh,
                                      int *sx, int *sy);
extern void circle_set_interpolation(int enable);
extern void circle_set_use_shader(int enable);
extern void circle_set_shader_params(int curvature,
			float curvature_x,
			float curvature_y,
			int mask,
			float mask_brightness,
			int gamma,
			int fake_gamma,
			int scanlines,
			int multisample,
			float scanline_weight,
			float scanline_gap_brightness,
			float bloom_factor,
			float input_gamma,
			float output_gamma,
			int sharper,
			int bilinear_interpolation);

// -----------------------------------------------------------------------
// Functions called from kernel layer into emulator layer
// -----------------------------------------------------------------------

// Init some common layer stuff about the machine being emulated.
// Must be called before launching emulator's main_program func.
extern void emu_machine_init(int raster_skip_enabled, int raster_skip2_enabled);

// Compares the previous button state for 'button_num' with
// the current state and will return a press or release event
// for that button if the button has a button assignment.
extern int emu_button_function(int device, int button_num, unsigned buttons,
                               int* btn_assignment, int* is_press);

// Ask emulator to logically OR in the joystick latch value associated
// with a USB button assignment.  button_bit is the power of 2 representing
// the list of USB buttons discovered and held by usb_button_bits array.
extern int emu_add_button_values(int device, unsigned button_bit);

// Functions to trigger emulated mouse move and button events
extern void emu_mouse_move(int x, int y);
extern void emu_mouse_button_left(int pressed);
extern void emu_mouse_button_right(int pressed);
extern void emu_mouse_button_middle(int pressed);
extern void emu_mouse_wheel_up(int pressed);
extern void emu_mouse_wheel_down(int pressed);

// Queue a joystick latch event for the main loop. Interrupt safe.
extern void emu_joy_interrupt_abs(int port, int device,
                                  int js_up,
                                  int js_down,
                                  int js_left,
                                  int js_right,
                                  int js_fire,
                                  int pot_x, int pot_y);

// Queue a quick function request for the main loop. Interrupt safe.
extern void emu_quick_func_interrupt(int button_assignment);

// Ask the main loop to switch to the safe video mode and reboot (C=+F7 held
// for 5 seconds). Interrupt safe: the key handler runs in the USB interrupt,
// where writing files to the card can lock up.
extern void emu_safe_mode_interrupt(void);

// Ask the main loop to write out disk images and reboot (power_off 0) or
// power off (1), as the menu's Power items do. Interrupt safe.
extern void emu_power_interrupt(int power_off);

// Queue a file (full path including volume, e.g. "SD:/games/x.d64") to be
// autostarted by the main loop, as if picked from Autostart in the menu.
// Interrupt safe. A newer request replaces one that hasn't run yet.
#define PENDING_EMU_AUTOSTART_MAX 560
extern void emu_autostart_interrupt(const char *path);

// Queues Switch to (once = 0) or Start once (once = 1) of profile id for the
// emulator main loop, as if chosen from Select profile. Interrupt safe.
#define PENDING_EMU_PROFILE_ID_MAX 33
extern void emu_profile_start_interrupt(const char *id, int once);

// Disk and cartridge changes queued for the emulator main loop, as the
// menu's Attach / Detach items do them; none resets the machine.
// path is a full path including volume, as for emu_autostart_interrupt.
// Interrupt safe. Requests run in the order queued; returns -1 if
// EMU_MEDIA_QUEUE_MAX are already waiting.
#define EMU_MEDIA_ATTACH_DISK 1
#define EMU_MEDIA_DETACH_DISK 2
#define EMU_MEDIA_DETACH_CART 3
#define EMU_MEDIA_QUEUE_MAX 4
extern int emu_media_interrupt(int op, int unit, const char *path);

// Copies the path of the disk image in drive unit (8-11) into out, or ""
// if none, as the main loop last saw it (it checks a few times a second
// and after each queued change). Safe from any core.
extern void emu_get_disk_name(int unit, char *out, unsigned out_size);

// The same for the attached cartridge image (see emux_get_cart_name).
extern void emu_get_cart_name(char *out, unsigned out_size);

// Ask emulator what the current gpio config index is.
extern int emu_get_gpio_config(void);

// Set a joystick latch value from a USB device. Interrupt safe.
extern void emu_set_joy_usb_interrupt(unsigned device, int value);

// Get the keycode binding for the given custom binding index.
extern long emu_get_key_binding(int index);

// Ask emulator to press/release keys by keycode.
extern void emu_key_pressed(long keycode);
extern void emu_key_released(long keycode);

// Get number of virtual joysticks available in this emulator.
extern int emu_get_num_joysticks(void);

// Enable/disable demo mode for this emulator.
extern void emu_set_demo_mode(int is_demo);

// Test whether the UI is currently activated or not.
extern int emu_is_ui_activated(void);

// Non-zero while USB Caps-Lock / Shift-Lock is engaged. Implemented in
// src/kernel.cpp; used by the menu so its text entry honours Shift-Lock.
extern int emu_get_keyboard_shiftlock(void);

// Send a key press/release to the UI. Should be called only when ui
// is activated.
extern void emu_ui_key_interrupt(long key, int pressed);

// Gets usb preferences set by config for this USB device.
extern void emu_get_usb_pref(int device, int *usb_pref,
                             int *x_axis, int *y_axis,
                             float *x_thresh, float *y_thresh);

// Tell emulator about known gamepad configuration. Used after usb init.
extern void emu_set_gamepad_info(int num_pads,
                                 int num_buttons[2],
                                 int axes[2],
                                 int hats[2]);

extern void emu_set_usb_gamepad_mapping_profile(int device, unsigned profile);
extern void emu_set_usb_gamepad_display_name(int device, const char *display_name);

// Test whether emulator is in a config mode where it wants to receive
// raw usb data.
extern int emu_wants_raw_usb(void);

// Send the emulator raw usb data. Used for configuring usb devices in menu.
extern void emu_set_raw_usb(int device,
                            unsigned buttons,
                            const int hats[6],
                            const int axes[16]);

extern void emu_exit(void);

#endif
