#!/bin/bash
#
# run_tests.sh
#
# BMC64 - A bare metal Commodore emulator for Raspberry Pi
# Copyright (C) 2026 aminch <https://github.com/aminch>
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.
#
# Builds the screen capture filename tests with the PC's C compiler and runs
# them. Used by make_all.sh (before the long build) and by the Makefile.
#

cd "$(dirname "$0")/../.." || exit 1

CC="${SCREEN_CAPTURE_TEST_CC:-cc}"
BIN=build/.screen_capture_name_test

if ! command -v "$CC" >/dev/null 2>&1
then
       echo "A host C compiler is required for the screen capture tests" >&2
       exit 1
fi

mkdir -p build
"$CC" -std=c11 -Wall -Wextra -Werror -Isrc/screen_capture \
       tools/screen_capture_test/screen_capture_name_test.c \
       src/screen_capture/screen_capture_name.c -o "$BIN" || exit 1
"./$BIN"
