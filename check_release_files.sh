#!/bin/bash
#
# check_release_files.sh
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

# Required files from the known-good BMC64 4.2 release.
REQUIRED_FILES=(
    # Root support files
    "LICENSE"
    "README.md"
    "licenses/README.txt"
    "licenses/GPL-3.0.txt"
    "licenses/GPL-2.0.txt"
    "licenses/Apache-2.0.txt"
    "licenses/LGPL-2.1.txt"
    "licenses/VICE.txt"
    "licenses/Plus4Emu.txt"
    "licenses/dotconf.txt"
    "licenses/libsndfile-interface.txt"
    "licenses/zlib.txt"
    "licenses/libpng.txt"
    "licenses/crt-pi.txt"
    "licenses/Linux-V3D.txt"
    "licenses/Mesa-MIT.txt"
    "licenses/Bescii-CC0.txt"
    "licenses/newlib.txt"
    "licenses/libgloss.txt"
    "licenses/GCC-Runtime.txt"
    "licenses/RaspberryPi-Firmware.txt"
    "bootcode.bin"
    "cmdline.txt"
    "config.txt"
    "fixup.dat"
    "machines.txt"
    "start.elf"

    # Wi-Fi firmware and redistribution licences
    "firmware/brcmfmac43430-sdio.bin"
    "firmware/brcmfmac43430-sdio.clm_blob"
    "firmware/brcmfmac43430-sdio.txt"
    "firmware/brcmfmac43436-sdio.bin"
    "firmware/brcmfmac43436-sdio.clm_blob"
    "firmware/brcmfmac43436-sdio.txt"
    "firmware/brcmfmac43436s-sdio.bin"
    "firmware/brcmfmac43436s-sdio.txt"
    "firmware/brcmfmac43455-sdio.bin"
    "firmware/brcmfmac43455-sdio.clm_blob"
    "firmware/brcmfmac43455-sdio.txt"
    "firmware/brcmfmac43456-sdio.bin"
    "firmware/brcmfmac43456-sdio.clm_blob"
    "firmware/brcmfmac43456-sdio.txt"
    "firmware/LICENCE.broadcom_bcm43xx"
    "firmware/LICENCE.cypress"
    "firmware/LICENCE.synaptics"

    # C64 files
    "C64/PUT_ROMS_HERE"
    "C64/bootstat.txt"
    "C64/rpi_maxi_pos.vkm"
    "C64/rpi_petsciiboard_sym.vkm"
    "C64/rpi_pimmodore_pos.vkm"
    "C64/rpi_pos.vkm"
    "C64/rpi_sym.vkm"
    "C64/rpi_sym_no.vkm"

    # C128 files
    "C128/PUT_ROMS_HERE"
    "C128/bootstat.txt"
    "C128/rpi_maxi_pos.vkm"
    "C128/rpi_pimmodore_pos.vkm"
    "C128/rpi_pos.vkm"
    "C128/rpi_sym.vkm"
    "C128/rpi_sym_de.vkm"

    # VIC20 files
    "VIC20/PUT_ROMS_HERE"
    "VIC20/bootstat.txt"
    "VIC20/rpi_maxi_pos.vkm"
    "VIC20/rpi_pimmodore_pos.vkm"
    "VIC20/rpi_pos.vkm"
    "VIC20/rpi_sym.vkm"

    # Plus/4 files
    "PLUS4/PUT_ROMS_HERE"
    "PLUS4/bootstat.txt"
    "PLUS4/rpi_maxi_pos.vkm"
    "PLUS4/rpi_pimmodore_pos.vkm"
    "PLUS4/rpi_pos.vkm"
    "PLUS4/rpi_sym.vkm"

    # Plus/4 emulator files
    "PLUS4EMU/PUT_ROMS_HERE"
    "PLUS4EMU/rpi_c16_keyrah_pos.vkm"
    "PLUS4EMU/rpi_maxi_pos.vkm"
    "PLUS4EMU/rpi_pimmodore_pos.vkm"
    "PLUS4EMU/rpi_pos.vkm"

    # PET files
    "PET/PUT_ROMS_HERE"
    "PET/rpi_buus_pos.vkm"
    "PET/rpi_buus_sym.vkm"
    "PET/rpi_grus_pos.vkm"
    "PET/rpi_grus_sym.vkm"
    "PET/rpi_pimmodore_buus_pos.vkm"
    "PET/rpi_pimmodore_grus_pos.vkm"

    # Cartridge files
    "carts/C64/delayjoy.crt"
    "carts/C64/delaykey.crt"
)

PI0_KERNEL_FILES=(
    "kernel.img"
    "kernel.img.c128"
    "kernel.img.pet"
    "kernel.img.plus4"
    "kernel.img.vic20"
)

PI2_KERNEL_FILES=(
    "kernel7.img"
    "kernel7.img.c128"
    "kernel7.img.pet"
    "kernel7.img.plus4"
    "kernel7.img.vic20"
)

PI3_KERNEL_FILES=(
    "kernel8-32.img"
    "kernel8-32.img.c128"
    "kernel8-32.img.pet"
    "kernel8-32.img.plus4"
    "kernel8-32.img.plus4emu"
    "kernel8-32.img.vic20"
)

# The Pi 4 (64-bit) and Pi 5, with what they boot with besides the kernel.
PI4_KERNEL_FILES=(
    "kernel8.img"
    "kernel8.img.c128"
    "kernel8.img.pet"
    "kernel8.img.plus4"
    "kernel8.img.plus4emu"
    "kernel8.img.vic20"
    "armstub8-rpi4.bin"
    "start4.elf"
    "fixup4.dat"
    "bcm2711-rpi-4-b.dtb"
    "bcm2711-rpi-400.dtb"
)

PI5_KERNEL_FILES=(
    "kernel_2712.img"
    "kernel_2712.img.c128"
    "kernel_2712.img.pet"
    "kernel_2712.img.plus4"
    "kernel_2712.img.plus4emu"
    "kernel_2712.img.vic20"
    "bcm2712-rpi-5-b.dtb"
    "bcm2712d0-rpi-5-b.dtb"
    "bcm2712-rpi-500.dtb"
    "overlays/bcm2712d0.dtbo"
)

# Required directories from the known-good BMC64 4.2 release.
REQUIRED_DIRECTORIES=(
    # Machine directories
    "C64"
    "C128"
    "VIC20"
    "PLUS4"
    "PLUS4EMU"
    "PET"

    # Cartridge directories
    "carts"
    "carts/C64"
    "carts/C128"
    "carts/VIC20"
    "carts/PLUS4"

    # User media directories
    "disks"
    "disks/C64"
    "disks/C128"
    "disks/VIC20"
    "disks/PLUS4"
    "disks/PET"
    "tapes"
    "tapes/C64"
    "tapes/C128"
    "tapes/VIC20"
    "tapes/PLUS4"
    "tapes/PET"
    "prg"

    # Snapshot directories
    "snapshots"
    "snapshots/C64"
    "snapshots/C128"
    "snapshots/VIC20"
    "snapshots/PLUS4"
    "snapshots/PET"

    # Other empty release directories
    "DRIVES"
    "tmp"
)

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]
then
    echo "Usage: $0 RELEASE_DIRECTORY [pi0|pi2|pi3|pi4|pi5]" >&2
    exit 2
fi

RELEASE_DIRECTORY=${1%/}
PI_MODEL=${2:-}

if [ ! -d "$RELEASE_DIRECTORY" ]
then
    echo "Release directory does not exist: $RELEASE_DIRECTORY" >&2
    exit 2
fi

case "$PI_MODEL" in
    "")
        REQUIRED_FILES+=("${PI0_KERNEL_FILES[@]}" "${PI2_KERNEL_FILES[@]}" "${PI3_KERNEL_FILES[@]}"
                         "${PI4_KERNEL_FILES[@]}" "${PI5_KERNEL_FILES[@]}")
        ;;
    pi0)
        REQUIRED_FILES+=("${PI0_KERNEL_FILES[@]}")
        ;;
    pi2)
        REQUIRED_FILES+=("${PI2_KERNEL_FILES[@]}")
        ;;
    pi3)
        REQUIRED_FILES+=("${PI3_KERNEL_FILES[@]}")
        ;;
    pi4)
        REQUIRED_FILES+=("${PI4_KERNEL_FILES[@]}")
        ;;
    pi5)
        REQUIRED_FILES+=("${PI5_KERNEL_FILES[@]}")
        ;;
    *)
        echo "Pi model must be pi0, pi2, pi3, pi4 or pi5: $PI_MODEL" >&2
        exit 2
        ;;
esac

missing_entries=0

# The updater's manifest, when the updater is built in (updater.cfg).
if [ "$(python3 "$(dirname "$0")/tools/update/updater_cfg.py" kernel)" = "yes" ]
then
    REQUIRED_FILES+=("bmc64-manifest.txt")
fi

for required_file in "${REQUIRED_FILES[@]}"
do
    if [ ! -f "$RELEASE_DIRECTORY/$required_file" ]
    then
        echo "Missing: $required_file"
        missing_entries=1
    fi
done

for notice in "$RELEASE_DIRECTORY"/licenses/*.txt
do
    if [ ! -s "$notice" ]
    then
        echo "Missing or empty license notice: $notice"
        missing_entries=1
    fi
done

for required_directory in "${REQUIRED_DIRECTORIES[@]}"
do
    if [ ! -d "$RELEASE_DIRECTORY/$required_directory" ]
    then
        echo "Missing directory: $required_directory"
        missing_entries=1
    fi
done

if [ "$missing_entries" -ne 0 ]
then
    echo "Release check failed."
    exit 1
fi

echo "Release check passed: ${#REQUIRED_FILES[@]} required files and ${#REQUIRED_DIRECTORIES[@]} required directories found."