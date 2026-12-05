include ../circle-stdlib/Config.mk
CIRCLE_STDLIB_HOME = ../circle-stdlib
include Config.mk

ifeq ($(BOARD),pi0)
CFLAGS_FOR_TARGET += "-DRASPI_LITE"
endif

# Opt-in storage I/O instrumentation (build with: ./make_all.sh <board> --io-stats).
ifeq ($(BMC64_IO_STATS),1)
CFLAGS_FOR_TARGET += -DBMC64_IO_STATS
CPPFLAGS_FOR_TARGET += -DBMC64_IO_STATS
endif

# Opt-in frame/audio performance instrumentation (build with: ./make_all.sh <board> --perf-stats).
ifeq ($(BMC64_PERF_STATS),1)
CFLAGS_FOR_TARGET += -DBMC64_PERF_STATS
CPPFLAGS_FOR_TARGET += -DBMC64_PERF_STATS
endif

OBJ = demo.o emux_api.o font.o io_stats.o joy.o kbd.o keycodes.o menu.o menu_text_layout.o menu_wifi.o menu_confirm_osd.o menu_reset_osd.o menu_key_binding.o menu_gpio.o menu_image_contents.o menu_keyset.o menu_switch.o menu_logging.o menu_logging_device.o menu_pi45.o menu_power.o menu_profiles.o menu_screen_capture.o machine_signal.o menu_tape_osd.o menu_timing.o menu_usb.o overlay.o perf_stats.o raspi_util.o text.o ui.o semaphore.o usb_gamepad_defaults.o

INCLUDES = -I $(CIRCLE_STDLIB_HOME)/install/$(NEWLIB_ARCH)/include \
	-I $(CIRCLE_STDLIB_HOME)/include \
	-I $(CIRCLE_STDLIB_HOME)/libs/circle/include \
	-I $(CIRCLE_STDLIB_HOME)/libs/circle/addon \
	-I $(CIRCLE_STDLIB_HOME)/libs/circle/addon/fatfs

all: libbmc64common.a

PYTHON ?= python3

license_text.inc: ../../LICENSE ../../tools/gen_license_assets.py text.h ui.h
	$(PYTHON) ../../tools/gen_license_assets.py

text.o: license_text.inc text.h
menu.o: text.h

%.o : %.cpp
	$(CXX_FOR_TARGET) $(INCLUDES) -c -O2 -o $@ $< $(CFLAGS_FOR_TARGET) $(CPPFLAGS_FOR_TARGET)

%.o : %.c
	$(CC_FOR_TARGET) $(INCLUDES) -c -O2 -o $@ $< $(CFLAGS_FOR_TARGET)

libbmc64common.a: $(OBJ)
	$(AR_FOR_TARGET) cr libbmc64common.a $(OBJ)
	$(RANLIB_FOR_TARGET) libbmc64common.a

clean:
	rm -rf *.o *.a
