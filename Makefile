#
# Makefile for a machine kernel image
#

CIRCLEHOME = third_party/circle-stdlib/libs/circle
NEWLIBDIR = third_party/circle-stdlib/install/arm-none-circle
VPATH = src

APP_INCLUDES = -I"$(NEWLIBDIR)/include" -I$(STDDEF_INCPATH) \
	      -Ithird_party/circle-stdlib/include \
	      -I$(CIRCLEHOME)/include \
	      -I$(CIRCLEHOME)/addon \
	      -Ithird_party/vice-3.3/src \
	      -Ithird_party/common \
	      -I$(CIRCLEHOME)/addon/fatfs \
	      -Ithird_party/zlib

ifeq ($(MACHINE_CLASS),RASPI_PLUS4EMU)
	APP_INCLUDES += -I "third_party/plus4emu/src"
endif

EXTRAINCLUDE += $(APP_INCLUDES)

OBJS	= src/main.o src/kernel.o src/new_io.o src/io_stats_bench.o src/perf_stats_env.o src/vicesound.o src/vicesoundbasedevice.o src/bmcmodem.o \
		  src/viceoptions.o src/viceapp.o src/vice_network.o src/network_time_sync.o src/fbl.o src/crt_pi_idx.o src/crt_pi_rgb.o \
				  src/webui/webui.o src/webui/webui_http.o src/webui/webui_fs.o src/webui/webui_machine.o src/webui/webui_profiles.o src/webui/webui_screen_capture.o src/webui/webui_assets.o src/keyboard/keyboard_router.o \
				  src/keyboard/keyboard_layout.o src/keyboard/layout_us.o src/keyboard/layout_uk.o src/keyboard/layout_no.o \
				  src/keyboard/layout_fr.o src/keyboard/layout_de.o src/keyboard/layout_latam.o src/keyboard/layout_c64.o src/keyboard/layout_positional.o src/keyboard/layout_maxi.o \
				  src/profiles/profile_store.o src/profiles/profile_boot.o src/profiles/profile_machine.o \
				  src/profiles/profile_kv.o src/profiles/profile_summary.o src/sdcard/sd_fs_fatfs.o src/sdcard/sd_fs_file.o \
				  src/power/power.o src/gpio/machine_signal.o

# PNG screen captures (src/screen_capture/, with libpng and zlib's
# compression). Its rules must not become the default goal.
include src/screen_capture/screen_capture.mk
.DEFAULT_GOAL :=
OBJS	+= $(SCREEN_CAPTURE_OBJS)

# The updater (src/update/, with zlib's decompression) is built in when
# updater.cfg says updater = on or kernel_only; otherwise a stub whose two
# entry points do nothing.
UPDATER_KERNEL := $(shell python3 tools/update/updater_cfg.py kernel 2>/dev/null)
UPDATER_OBJS = src/update/update_boot.o src/update/update_view.o src/update/update_host.o \
		  src/update/update_apply.o src/update/update_plan.o src/update/update_manifest.o \
		  src/update/update_zip.o src/update/update_hash.o $(ZLIB_INFLATE)
ifeq ($(UPDATER_KERNEL),yes)
OBJS	+= $(UPDATER_OBJS)
else
OBJS	+= src/update/update_stub.o
endif

ifeq ($(MACHINE_CLASS),RASPI_PLUS4EMU)
OBJS	+= src/plus4emulatorcore.o
else
OBJS	+= src/viceemulatorcore.o
endif

# The Raspberry Pi 4 and 5
include src/pi45/pi45.mk

include $(CIRCLEHOME)/Rules.mk

CFLAGS += $(APP_INCLUDES) -D $(MACHINE_CLASS)
# zlib (third_party/zlib) without its gz* file functions; libpng and the
# updater supply zalloc/zfree.
CFLAGS += -DZ_SOLO
CPPFLAGS += $(APP_INCLUDES) -D $(MACHINE_CLASS) -fno-exceptions -fno-rtti

# Opt-in storage I/O instrumentation.
ifeq ($(BMC64_IO_STATS),1)
CFLAGS += -DBMC64_IO_STATS
CPPFLAGS += -DBMC64_IO_STATS
endif

# Opt-in frame/audio performance instrumentation.
ifeq ($(BMC64_PERF_STATS),1)
CFLAGS += -DBMC64_PERF_STATS
CPPFLAGS += -DBMC64_PERF_STATS
endif

# The web UI's static assets are embedded in the image via a generated C
# source. Regenerate it from src/webui/assets/ whenever an asset or the
# generator changes. The generated file is committed, so builds without a
# Python interpreter fall back to that copy.
PYTHON ?= $(shell command -v python3 2>/dev/null || command -v python 2>/dev/null)
WEBUI_ASSET_SRCS = $(shell find src/webui/assets -type f)

# The web UI's JavaScript tests must pass before the assets are embedded. They
# need Node.js, which get_gnu_toolchain.sh puts on PATH. The stamp file means
# they only run again when the code they test or the tests themselves change.
WEBUI_TEST_SRCS = src/webui/assets/js/basic.js src/webui/assets/js/profiles_data.js $(wildcard tools/webui_test/*.js tools/webui_test/*.mjs)
WEBUI_TEST_STAMP = build/.webui_tests.stamp

$(WEBUI_TEST_STAMP): $(WEBUI_TEST_SRCS)
	@command -v node >/dev/null 2>&1 || { echo "Node.js is required to run the web UI tests: source get_gnu_toolchain.sh" >&2; exit 1; }
	@echo "  TEST  web UI"
	@node tools/webui_test/run_tests.mjs
	@mkdir -p $(dir $@) && touch $@

src/webui/webui_assets.c: $(WEBUI_ASSET_SRCS) tools/gen_webui_assets.py release/release_digests.txt $(wildcard updater.cfg) | $(WEBUI_TEST_STAMP)
ifeq ($(PYTHON),)
	@echo "  WARN  no python interpreter found; using committed $@"
	@touch $@
else
	@echo "  GEN   $@"
	@$(PYTHON) tools/gen_webui_assets.py
endif

KEYBOARD_TEST_CC ?= cc
KEYBOARD_TEST_STAMP = build/.keyboard_tests.stamp
KEYBOARD_TEST_BIN = build/.keyboard_router_test
KEYBOARD_TEST_SRCS = tools/keyboard_test/keyboard_router_test.c tools/keyboard_test/run_tests.sh src/keyboard/keyboard_router.c \
					 src/keyboard/keyboard_router.h third_party/common/kbd.c \
					 src/keyboard/keyboard_layout.h src/keyboard/keyboard_layout.c $(wildcard src/keyboard/layout_*.c)

$(KEYBOARD_TEST_STAMP): $(KEYBOARD_TEST_SRCS)
	@echo "  TEST  keyboard"
	@KEYBOARD_TEST_CC=$(KEYBOARD_TEST_CC) tools/keyboard_test/run_tests.sh
	@mkdir -p $(dir $@) && touch $@

src/keyboard/keyboard_router.o: $(KEYBOARD_TEST_STAMP)

PROFILES_TEST_CC ?= cc
PROFILES_TEST_STAMP = build/.profiles_tests.stamp
PROFILES_TEST_BIN = build/.profiles_test
PROFILES_TEST_SRCS = tools/profiles_test/profiles_test.c tools/profiles_test/run_tests.sh tools/sdcard/sd_fs_posix.c \
					 $(wildcard src/profiles/*.c) $(wildcard src/profiles/*.h) $(wildcard src/sdcard/*.c) $(wildcard src/sdcard/*.h)

$(PROFILES_TEST_STAMP): $(PROFILES_TEST_SRCS)
	@echo "  TEST  profiles"
	@PROFILES_TEST_CC=$(PROFILES_TEST_CC) tools/profiles_test/run_tests.sh
	@mkdir -p $(dir $@) && touch $@

src/profiles/profile_store.o: $(PROFILES_TEST_STAMP)

SCREEN_CAPTURE_TEST_CC ?= cc
SCREEN_CAPTURE_TEST_STAMP = build/.screen_capture_tests.stamp
SCREEN_CAPTURE_TEST_BIN = build/.screen_capture_name_test
SCREEN_CAPTURE_TEST_SRCS = tools/screen_capture_test/screen_capture_name_test.c \
					 tools/screen_capture_test/run_tests.sh src/screen_capture/screen_capture_name.c \
					 src/screen_capture/screen_capture_name.h

$(SCREEN_CAPTURE_TEST_STAMP): $(SCREEN_CAPTURE_TEST_SRCS)
	@echo "  TEST  screen capture"
	@SCREEN_CAPTURE_TEST_CC=$(SCREEN_CAPTURE_TEST_CC) tools/screen_capture_test/run_tests.sh
	@mkdir -p $(dir $@) && touch $@

src/screen_capture/screen_capture_name.o: $(SCREEN_CAPTURE_TEST_STAMP)

FILTERED_CIRCLE_NEWLIB = libcirclenewlib-bmc64.a

$(FILTERED_CIRCLE_NEWLIB): $(NEWLIBDIR)/lib/libcirclenewlib.a
	@cp $< $@
	@$(AR) d $@ io.o

EXTRACLEAN += $(FILTERED_CIRCLE_NEWLIB)
EXTRACLEAN += $(OBJS) $(DEPS)
# make_machines.sh invokes an unqualified "make clean", for which
# MACHINE_CLASS is unset. Remove both mutually exclusive core objects so a
# previous machine build cannot link against a differently configured Circle.
EXTRACLEAN += src/plus4emulatorcore.o src/viceemulatorcore.o
EXTRACLEAN += $(UPDATER_OBJS) src/update/update_stub.o
EXTRACLEAN += $(PNG_CONF)
EXTRACLEAN += $(KEYBOARD_TEST_STAMP) $(KEYBOARD_TEST_BIN)
EXTRACLEAN += $(PROFILES_TEST_STAMP) $(PROFILES_TEST_BIN)
EXTRACLEAN += $(SCREEN_CAPTURE_TEST_STAMP) $(SCREEN_CAPTURE_TEST_BIN)

$(TARGET).img: $(FILTERED_CIRCLE_NEWLIB)

LIBS := $(VICELIBS) \
        third_party/common/libbmc64common.a \
        $(NEWLIBDIR)/lib/libm.a \
	$(NEWLIBDIR)/lib/libc.a \
	$(FILTERED_CIRCLE_NEWLIB) \
 	$(CIRCLEHOME)/addon/SDCard/libsdcard.a \
  	$(CIRCLEHOME)/lib/usb/libusb.a \
 	$(CIRCLEHOME)/lib/input/libinput.a \
 	$(CIRCLEHOME)/lib/fs/libfs.a \
  	$(CIRCLEHOME)/lib/net/libnet.a \
  	$(CIRCLEHOME)/addon/vc4/vchiq/libvchiq.a \
	$(CIRCLEHOME)/addon/vc4/interface/bcm_host/libbcm_host.a \
	$(CIRCLEHOME)/addon/vc4/interface/khronos/libkhrn_client.a \
	$(CIRCLEHOME)/addon/vc4/interface/vcos/libvcos.a \
	$(CIRCLEHOME)/addon/vc4/interface/vmcs_host/libvmcs_host.a \
  	$(CIRCLEHOME)/addon/linux/liblinuxemu.a \
	$(CIRCLEHOME)/addon/fatfs/libfatfs.a \
	$(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a \
	$(CIRCLEHOME)/addon/wlan/libwlan.a \
	$(CIRCLEHOME)/lib/sound/libsound.a \
  	$(CIRCLEHOME)/lib/sched/libsched.a \
  	$(CIRCLEHOME)/lib/libcircle.a

include src/pi45/pi45_libs.mk
