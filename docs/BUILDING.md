# Build Instructions

These instructions have been tested on Debian/Ubuntu/Mint distributions. If you are using a different platform or distribution, adjust accordingly. For example, changing *apt* to *yum* on CentOS.

----
## Prerequisites
1. If your system doesn't already have them, install all of the regular build tools:

        sudo apt-get install git build-essential automake autoconf libtool pkg-config autoconf-archive autotools-dev

2. Install the 65xx cross assembler:

        sudo apt-get install xa65

3. Install other prerequisites you may need:

        sudo apt-get install make cmake automake m4 bison byacc flex texinfo

----

## Downloading The Required Files

1. Clone the repo:

        cd /path/to/store/files/
        git clone https://github.com/randyrossi/bmc64.git --recursive


----
## Building

Below are the individual steps to clean and build useful when developing. For a one step build process see the `build_sdcard.sh` below.

1. If this is your first time building, run *clean_all.sh* from the bmc64 directory:

        cd /path/to/store/files/bmc64/
        ./clean_all.sh

2. Run *make_all.sh* from the bmc64 directory to build the third party libraries and kernel:

        cd /path/to/store/files/bmc64/
        ./make_all.sh [pi0|pi2|pi3|pi4|pi5]

        NOTE: In the above, set the required Pi version, such as ./make_all.sh pi3

3. Run *make_machines.sh* to build the kernel images for each machine (C64, C128, etc):

        cd /path/to/store/files/bmc64/
        ./make_machines.sh [pi0|pi2|pi3|pi4|pi5]

        NOTE: In the above, set the required Pi version, such as ./make_machines.sh pi3


----
## Output
Once the *make_all.sh* build is complete, you will have a kernel file for the Pi version that you built for:

* *Raspberry Pi Zero*: kernel.img
* *Raspberry Pi 2*: kernel7.img
* *Raspberry Pi 3*: kernel8-32.img
* *Raspberry Pi 4*: kernel8-rpi4.img (kernel8.img on the SD card) and armstub8-rpi4.bin
* *Raspberry Pi 5*: kernel_2712.img

Once the *make_machines.sh* build is complete, you will have kernel files with a suffix (.c64, .c128, .vic20, etc) for the Pi version that you built for. For example, if pi3 was used you might get the following files:

* kernel8-32.img.c128
* kernel8-32.img.c64
* kernel8-32.img.pet
* kernel8-32.img.plus4
* kernel8-32.img.plus4emu
* kernel8-32.img.vic20


----
## More About The Build Files

* *clean\_all.sh*: Cleans everything
* *make\_all.sh [pi0|pi2|pi3|pi4|pi5]*: Builds third party libraries (Vice/Circle) and will also build a C64 image for the selected Pi model. This step will likely fail if you don't run *clean\_all.sh* first.
* *make\_machines.sh [pi0|pi2|pi3|pi4|pi5]*: Builds all machines for the selected Pi model. This step will likely fail if you don't run *make\_all.sh* first.

### Tag release CI

Pushing a `v*` tag starts the GitHub Actions release workflow. It first checks
that the tag matches the source version, then builds `pi0`, `pi2`, `pi3`, `pi4`, and `pi5`
in parallel on separate runners. Each board builds all six emulator kernels
and uploads them as a board-named artifact.

Only after all five builds succeed does a separate release job download the
artifacts into `pi0/`, `pi2/`, `pi3/`, `pi4/`, and `pi5/`. It uses a fresh recursive checkout
in `pi3/` for the support files and packaging scripts, then runs
`make_release.sh` to assemble and validate the complete SD-card release zip
(including licenses, Wi-Fi firmware, and the updater manifest when enabled).
The zip is attached to a draft GitHub release, as before. Intermediate kernel
artifacts are retained for one day.

This does not change local builds: `build_sdcard.sh` still builds the requested
boards sequentially.


----
## Problems
1. When you run *make\_all.sh* you get an error such as '#error "<dirent.h> not supported"'

    Ensure you have all of the build tools installed from the prerequisites step.
    
    If it still does not work, try rebooting your machine and following the "Building" steps again.

2. When you run one of the build scripts (*clean\_all.sh*, *make\_all.sh* or *make\_machines.sh*), you get an error such as 'arm-eabi-g++: Command not found'

    Before you build, set the PREFIX environment variable so arm-none-eabi-g++ is used instead since the *GNU Embedded Toolchain for Arm* download seems to only have the commands with "none" in the filenames. For example: export PREFIX=arm-none-eabi-

    This applies to the Pi 0, 2 and 3 builds only. The Pi 4 and 5 builds always use the 64-bit aarch64-none-elf toolchain.

3. I have a different build issue...

    * Ensure you have all prerequisites installed.
    * Ensure you follow each step above.
    * Ensure you run the build scripts in the following order: *clean\_all.sh*, *make\_all.sh*, *make\_machines.sh*

----
## Building SDCard Layout

To build a full SDCard layout use the *build_sdcard.sh*. 

This will use all of the above scripts together to build a full SDCard layout in the 'build/sdcard' folder. 

If you pass no arguments it will build all five Pi versions pi0,pi2,pi3,pi4,pi5. Or you can pass one of the Pi versions to build a single version.

        cd /path/to/store/files/bmc64/
        ./build_sdcard.sh [pi0|pi2|pi3|pi4|pi5]

        NOTE: In the above, optinally set the required Pi version, such as ./build_sdcard.sh pi3 to build a single version

### Development options

If you need to build a kernel with additional logging and memory debugging you can build just a single machine.

To build and stage one emulator image, add `--machine` followed by `c64`, `c128`, `vic20`, `plus4`, `plus4emu`, or `pet`. The selected build preserves matching image and debug artifacts (`.elf`, `.lst`, and `.map`) with the machine suffix.

        ./build_sdcard.sh pi3 --machine vic20

#### KASAN memory debugging

For a KASAN diagnostic build, set `KASAN_ENABLED = 1` in Circle's `Config.mk` before running the script, or pass `--kasan`. The script preserves an enabled setting when it regenerates Circle's configuration.

For a build with the storage I/O instrumentation (SD/FatFs counters, the "I/O Statistics" menu screen, the raw-device benchmark, and boot/shutdown counter dumps to `/bmc64.log`), pass `--io-stats`. It is compiled out entirely by default. `--kasan` and `--io-stats` are also accepted directly by `make_all.sh`, e.g. `./make_all.sh pi3 --io-stats`.

#### IO performance metrics

If you build with the individual scripts rather than `build_sdcard.sh`, pass `--io-stats` to **both** `make_all.sh` and `make_machines.sh` (e.g. `./make_all.sh pi3 --io-stats` then `./make_machines.sh pi3 --io-stats`) — `make_machines.sh` rebuilds the common library and the per-machine kernels, so it needs the flag too.

#### General performance metrics

For a build with the frame-budget and audio performance instrumentation, pass `--perf-stats`. Every 10 seconds it prints one `[perf] {...}` line to `/bmc64.log` and the serial console (enable one of them in `cmdline.txt`) describing how much of each frame's time budget the emulator used, missed vertical blanks and the audio buffer level. It is compiled out entirely by default and can be combined with `--io-stats`. As with `--io-stats`, pass `--perf-stats` to **both** `make_all.sh` and `make_machines.sh` when using the individual scripts. `make_all.sh` is also what passes it into the VICE build. See [tools/perftest/README.md](../tools/perftest/README.md) for how to capture and read the report. `build_sdcard.sh --perf-stats` also copies the test workloads from `tools/perftest/` into `prg/` on the staged card. It currently instruments the VICE-based machines only, not Plus4Emu.
### License assets

The build generates the OSD license text from the root `LICENSE`.
SD-card and release packaging refresh and include the
[`licenses/`](../sdcard/licenses/README.txt) folder.
To regenerate manually or check for stale files:

        python3 tools/gen_license_assets.py
        python3 tools/gen_license_assets.py --check


## Configuring The Updater

The updater (see [UPDATING.md](UPDATING.md)) is configured by *updater.cfg* in the top folder of the repository. It has two settings:

        # on, kernel_only or off
        updater = on

        # GitHub repository (owner/name) whose releases are official
        repo = randyrossi/bmc64

| `updater` | What is built |
| --- | --- |
| `on` | The updater in BMC64 and the Web UI's Update page. |
| `kernel_only` | The updater in BMC64 only, with no Update page: an update is just a release zip copied to the card as `bmc64-update.zip`, which BMC64 applies at boot. |
| `off` | No updater: `src/update/` and zlib's decompression are left out and `bmc64-update.zip` is ignored. There is no Update page, releases get no `bmc64-manifest.txt`, and `make_all.sh` skips the updater's tests and its check for new releases. |

**To remove the updater completely, delete *updater.cfg*.** No file is the same as `updater = off`.

`repo` is used for two things:

- the Update page (`on` only) lists and trusts that repository's releases
- the release tools (`tools/update/gen_update_manifest.py`, which `make_all.sh` runs) find its newly published releases and add them to the release history that every release's `bmc64-manifest.txt` is made from.

With `kernel_only`, BMC64 itself never uses `repo`. The kernel only reads the `bmc64-update.zip` on the card. Leave `repo` empty to never contact GitHub: the Update page then shows no release list and recognises only the releases built into it, and the release history has to be kept by hand (`gen_update_manifest.py add`). It isn't used with `off`.

The settings are read by `tools/update/updater_cfg.py`, which the `Makefile`, the build and release scripts, `tools/gen_webui_assets.py` and `tools/update/gen_update_manifest.py` all use. The Web UI gets them in `src/webui/assets/update/settings.js`, which the build writes, don't edit it. Run a build after changing *updater.cfg*.

### For forks

If you publish your own releases, set `repo` to your own GitHub repository, so the Update page offers and recognises your releases instead of these ones. Then:

1. Make your releases official in the Web UI: empty `release/release_digests.txt` (so these releases are no longer recognised as official in your builds) and run:

        python3 tools/update/gen_update_manifest.py seed --cache /path/to/zip/cache

   This adds your published releases to `release/release_digests.txt` and `release/manifest_history.txt`, and regenerates `src/webui/assets/update/official_releases.js`.
2. Keep `release/manifest_history.txt` as it is. It lists the files of these releases, which lets the updater recognise untouched files on cards that came from them.
3. Commit the changed files. After that, each build's `make_all.sh` adds your newly published releases (`gen_update_manifest.py sync`).

See [tools/update/GEN_UPDATE_MANIFEST.md](../tools/update/GEN_UPDATE_MANIFEST.md) for the release history and the manifest.

## Building A Test Update

Use *build_test_update.sh* when you change the updater, anything it installs, or the release layout, and want to try an update on a real Pi before making a release. See [UPDATING.md](UPDATING.md) for how updates work for users.

It turns the card staged by `build_sdcard.sh` into an update package, `build/bmc64-update.zip`, the same way a release zip is made (with a `bmc64-manifest.txt`). The zip holds exactly what is in `build/sdcard`, neither that folder nor `release/manifest_history.txt` is changed.

        cd /path/to/store/files/bmc64/
        ./build_sdcard.sh pi3
        ./build_test_update.sh [version]

        NOTE: With no version the package is labelled one version above the source's VERSION_STRING (e.g. 5.1.11 -> v5.1.12), so it shows as an update. Give a version to test other cases: the same version shows as a repair, a lower one as a downgrade.

To test it:

1. The Pi must run a build that includes the updater: copy a staged `build/sdcard` to the SD card first.
2. Make the card differ from the package, or there is nothing to update. For example, edit `C64/rpi_pos.vkm` (shows as *Changed*), delete `C64/rpi_sym.vkm` (shows as *New*), or build again after changing the code so the kernels differ (shows as *Update*).
3. Copy `build/bmc64-update.zip` to the top folder of the SD card, keeping the name, with a card reader or the Web UI's *Files* or *Update* page. The *Update* page warns that a test package doesn't match a release on GitHub, upload it with *Upload anyway, at my own risk*.
4. Boot. The update view lists the files that differ after applying, `/backup/v<old version>/update-report.txt` lists what was replaced, added and kept.

For more on the package and its manifest see [tools/update/GEN_UPDATE_MANIFEST.md](../tools/update/GEN_UPDATE_MANIFEST.md).

----
## Resources

* [https://github.com/raspberrypi/tools](https://github.com/raspberrypi/tools)
* [https://developer.arm.com/open-source/gnu-toolchain/gnu-rm/downloads](https://developer.arm.com/open-source/gnu-toolchain/gnu-rm/downloads)


----
## Dependencies

These are the git hashes for the repos under circle-stdlib this project is known to work with. BMC64 follows the submodule revisions pinned by circle-stdlib. After pulling a BMC64 update that moves circle-stdlib, or adds a submodule (libpng, `third_party/libpng`, for screen captures), run `git submodule update --init --recursive`. If the patches don't apply successfully, reset the repos using "git reset HASH --hard" in the following directories:

* circle-stdlib: 4fbab627a86f2bfba1697c1b4d3f310c48be27aa (v21)
* libs/circle: 7a81e1b480fe7d19fc1fc695b89bff0a0848f44b (tag Step51.1.1)
* libs/circle/addon/wlan/hostap: 966cab4a3bc958e7ff304a46d91a6172a1bfecaf
* libs/circle-newlib: 5b9ff4ce0c0b2ba6e16a206de4d6891ad6efae22
* libs/mbedtls: 2fc8413bfcb51354c8e679141b17b3f1a5942561 (v2.28.10)

----
## Manual Installation of GNU Toolchain for Arm (Optional)

Installation and use of the GNU toolchain is automated by the build scripts. To optionally install it manually follow the steps below

The Pi 0, 2 and 3 builds use the 32-bit `arm-none-eabi` toolchain. The Pi 4 and 5 builds use the 64-bit `aarch64-none-elf` toolchain. If you build for both, you need both toolchains, and `ARM_HOME` must point to the right one for the board you are building.

1. Download and unpack the *GNU Embedded Toolchain for Arm*:

    * Visit [https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm/downloads](https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm/downloads)
    * Download the package for your system. For example, at the time of writing [arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-eabi.tar.xz](https://gitlab.arm.com/api/v4/projects/tooling%2Fgnu-toolchains-for-arm/packages/generic/gnu-toolchain/15.2.rel1/arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-eabi.tar.xz) (Pi 0, 2 and 3) and [arm-gnu-toolchain-15.2.rel1-x86_64-aarch64-none-elf.tar.xz](https://gitlab.arm.com/api/v4/projects/tooling%2Fgnu-toolchains-for-arm/packages/generic/gnu-toolchain/15.2.rel1/arm-gnu-toolchain-15.2.rel1-x86_64-aarch64-none-elf.tar.xz) (Pi 4 and 5) were available for Linux x86\_64.
    * Once downloaded, extract the file somewhere. Note down the path to the extracted directory. This will be used later.
    * In the extracted directory, find the /lib/gcc/arm-none-eabi/ (or /lib/gcc/aarch64-none-elf/) directory and note down the version number. This will be used later.

2. Set the ARM_HOME environment variable to point to the extracted Arm toolchain directory:

        export ARM_HOME=/path/to/extracted/toolchain/directory

3. Set the PATH environment variable to point to the Arm toolchain's *bin* directory:

        export PATH=$PATH:$ARM_HOME/bin

4. Set the ARM_VERSION environment variable to the version number you noted previously:

        export ARM_VERSION=15.2.1

## Manual Installation of Node.js (Optional)

Node.js 22.12 or newer is needed to run the web UI tests, which must pass for the build to succeed. You don't need to install it: the build scripts use the one on your `PATH` if it is new enough, and otherwise download one (with `curl` or `wget`) along with the Arm toolchain. To optionally install it manually instead, follow the instructions for your system at [https://nodejs.org/en/download](https://nodejs.org/en/download), then check it's new enough and on your `PATH`:

    node --version   # must print v22.12.0 or newer
