# BMC64 Web API

The [Web UI](WEBUI.md) is built on a small HTTP API that other programs can
use too, for example to copy games onto the card and start them from a PC.
This page is the contract for that API. Anything not described here, such as
the static page files, can change at any time.

The API is only available when the Web UI is enabled on the device. See
[WEBUI.md](WEBUI.md) for how to enable it and set a PIN.

## Versioning

`GET /api/status` returns `"api_version"`, a whole number. **The current
version is 1.** It is separate from the BMC64 release number (`"version"`).

- **Compatible changes keep the version number.** These are new endpoints,
  new optional query parameters, new fields in a JSON response, and new
  values in a list. Clients must ignore fields they don't recognise.
- **Breaking changes increase the version number.** These are removing or
  renaming an endpoint, parameter or field, changing a field's type, and
  changing what an existing call does. 

Check `api_version` when you connect, and refuse to run (or warn the user)
if it is higher than the version you were written for. A device too old to
report `api_version` (BMC64 5.5.3 and earlier) speaks version 1 without the
additions marked *since 5.5.4* below.

## Connecting

- **Address.** The device answers at the address shown as *IP Address* in
  BMC64's *Network* menu, on port 80, or on 8080 if port 80 can't be used.
- **One request at a time.** The server handles one request at a time, in
  the order they arrive. Don't open many connections in parallel, and leave
  some time between status polls (once every second or two is plenty).
- **PIN.** When a PIN is set, every request needs HTTP Basic Auth with the
  PIN as the password. The username is ignored. A wrong or missing PIN gets
  `401`, and a wrong PIN also waits half a second before answering.
- **The `X-BMC64-Web` header.** Calls marked *header* below are refused with
  `403` unless the request carries `X-BMC64-Web: 1`. A web page on another
  site can't send that header, so this stops other sites from using a
  browser's saved PIN to change the device. Sending it on every request is
  fine.
- **No CORS.** The server never answers CORS preflights, so a web page served
  from anywhere else can't call the API from a browser. Desktop and mobile
  apps are not affected.
- **Errors.** Anything other than `2xx` has a short plain-text body saying what
  went wrong (for example `no such file`). The wording is for people and may
  change; use the status code in your program.
- **Text.** JSON is UTF-8. File names on the card are read in code page 850
  and sent as UTF-8.

### Paths and volumes

Files are named with two query parameters:

| Parameter | Meaning |
| --- | --- |
| `vol` | The volume: the SD card's id as `GET /api/volumes` reports it (normally `SD`), or `USB`, `USB2` or `USB3` for a USB stick. Leave it out for the SD card. |
| `path` | An absolute path inside that volume, starting with `/`, such as `/games/elite.d64`. Use `/` as the separator. |

URL-encode both values. A path containing `..` is refused with `400`.

### Requests that are queued

Some calls ask the emulator to do something: autostart, attach or detach,
reset, profile changes, reboot, shut down. These answer `202 Accepted` as soon
as the request is queued, before the emulator acts on it. Whether it worked
isn't part of the reply. Read `GET /api/status` afterwards to see the
result, for example `drives` after attaching a disk.

## Endpoints

| Method and path | Header | Does |
| --- | --- | --- |
| `GET /api/status` | | Machine, network, profile and drive status |
| `GET /api/volumes` | | The SD card and USB sticks, with their size |
| `GET /api/fs/list` | | List a folder |
| `GET /api/fs/download` | | Download a file |
| `POST /api/fs/upload` | | Upload a file |
| `POST /api/fs/save` | header | Replace a config file |
| `POST /api/fs/delete` | with `recursive=1` | Delete a file or folder |
| `POST /api/fs/mkdir` | header | Create a folder |
| `POST /api/fs/rename` | header | Rename a file or folder |
| `POST /api/fs/autostart` | | Autostart a file |
| `POST /api/drive/attach` | header | Attach a disk image to a drive *(since 5.5.4)* |
| `POST /api/drive/detach` | header | Detach a drive's disk image *(since 5.5.4)* |
| `POST /api/cart/detach` | header | Detach the cartridge *(since 5.5.4)* |
| `POST /api/reset` | | Hard reset the emulated machine |
| `POST /api/screen-capture` | header | Save a PNG screen capture *(since 5.6.1)* |
| `POST /api/reboot` | header | Restart BMC64 |
| `POST /api/shutdown` | header | Power off |
| `GET /api/profiles/files` | | All profile files in one reply |
| `POST /api/profiles/start` | header | Restart into a profile |
| `POST /api/webui/disable` | | Stop the Web UI until the next boot |

### GET /api/status

```json
{
  "api_version": 1,
  "hostname": "bmc64",
  "version": "5.5.4",
  "machine": "C64",
  "model": "Raspberry Pi 3 Model B+",
  "ip": "192.168.1.40",
  "net_status": 13,
  "net_text": "connected (Wi-Fi)",
  "uptime_secs": 8123,
  "soc_temp_c": 48.6,
  "throttled": 0,
  "profile_id": "main",
  "profile_name": "Main",
  "profiles_in_use": false,
  "profile_error": "",
  "caps": {
    "settings": "/settings.txt",
    "run": ["d64", "d71", "d81", "d82", "g64", "x64", "t64", "tap", "prg", "p00", "crt"],
    "basic": "v2",
    "c64_section": "C64",
    "cart_detach": true
  },
  "drives": [
    {"unit": 8, "vol": "SD", "path": "/games/elite.d64"},
    {"unit": 9, "vol": "", "path": ""},
    {"unit": 10, "vol": "", "path": ""},
    {"unit": 11, "vol": "", "path": ""}
  ],
  "cart": {"vol": "SD", "path": "/carts/action_replay.crt"}
}
```

| Field | Meaning |
| --- | --- |
| `api_version` | This API's version (see [Versioning](#versioning)). *Since 5.5.4.* |
| `version` | The BMC64 release |
| `machine` | `C64`, `C128`, `VIC20`, `Plus4`, `Plus4Emu` or `Pet` |
| `model` | The Raspberry Pi model |
| `net_status`, `net_text` | Network state as a number and as text |
| `soc_temp_c` | Chip temperature in °C, or `null` if not known |
| `throttled` | The Pi firmware's under-voltage and throttling bits, or `null` |
| `profile_id`, `profile_name` | The [profile](PROFILES.md) running now |
| `profile_error` | Why the last `POST /api/profiles/start` failed, or `""` |
| `caps.run` | File extensions `POST /api/fs/autostart` accepts on this machine (empty on the PET) |
| `caps.cart_detach` | `true` if `POST /api/cart/detach` works on this machine (every machine with a cartridge port: all but the PET). *Since 5.5.4.* |
| `drives` | The disk image in each drive 8–11, as a `vol` and `path` you can pass back to the file calls. Both are `""` when the drive has no image. A folder mounted as a drive (IEC) is not an image and shows as `""`. A path attached from outside the SD card and USB sticks is shown as given. Updated a few times a second. *Since 5.5.4.* |
| `cart` | The attached cartridge image, as a `vol` and `path` like a drive's, or both `""` when none is attached. Where a machine has several cartridge slots (Plus/4), the first one in use. On the VICE Plus/4 only cartridges attached from BMC64's menu are known; one attached any other way shows as `""`. Always `""` on the PET. *Since 5.5.4.* |

While BMC64 is restarting (after a reboot, profile change or machine switch)
status fails or the connection is refused until it is back.

### GET /api/volumes

```json
{"volumes": [
  {"id": "SD", "kind": "sdcard", "total_kb": 30535680, "free_kb": 29000000},
  {"id": "USB", "kind": "usb", "total_kb": 7812500, "free_kb": 7000000}
]}
```

Only USB sticks that are plugged in and readable are listed. A stick's
`total_kb` and `free_kb` are left out if its size can't be read.

### GET /api/fs/list?vol=&path=

```json
{"vol": "SD", "path": "/games", "entries": [
  {"name": "elite.d64", "size": 174848, "dir": false, "mtime": "2024-03-01T12:00:00"},
  {"name": "demos", "size": 0, "dir": true, "mtime": "2024-03-01T12:00:00"}
], "truncated": false}
```

`mtime` is the time stored on the card, with no time zone, or `""` if there
is none. `"edit": true` marks a file `POST /api/fs/save` will replace.
`"protected": true` marks an entry that delete and rename refuse. At most
6000 entries are listed; `truncated` is `true` if there were more. Errors:
`404` if the folder doesn't exist.

### GET /api/fs/download?vol=&path=

The file's bytes, as `application/octet-stream`. Errors: `404` if the file
doesn't exist.

### POST /api/fs/upload?vol=&path=

The request body is the file. A `Content-Length` header is required (`411`
without one).

| Parameter | Meaning |
| --- | --- |
| `overwrite=1` | Replace a file that is already there. Without it the answer is `409`. |
| `mtime=YYYY-MM-DDTHH:MM:SS` | The file's modified time, in local time. Without it the file gets the device's current time. |

The file is written as `<name>.part` and renamed when complete, so a failed
upload doesn't leave a half-written file under the real name. Answers `200`
with `{"ok":true,"size":<bytes>}`. Create missing folders with
`POST /api/fs/mkdir` first. Errors: `403` for BMC64's own config files and anything
under `/firmware`, `409` if the path is a folder, `400` if the body was
shorter than `Content-Length`, `507` if the volume is full.

### POST /api/fs/save?vol=&path= *(header)*

Replaces one of BMC64's config files on the SD card with the request body:
`settings*.txt`, `vice.ini`, `cmdline.txt`, `config.txt`, `machines.txt` or
`wpa_supplicant.conf` in the card's top folder, a keyboard mapping (`*.vkm`)
in any folder, or a profile file. `GET /api/fs/list` marks these with
`"edit": true`. Text
only, up to 256 KB. The old version is kept as `<name>.bak`. Errors: `403` for
any other file, `413` if too large, `400` if not text.

### POST /api/fs/delete?vol=&path=

Deletes a file or an empty folder. With `recursive=1` (needs the header) a
folder is deleted together with everything in it. Errors: `404` if not
found, `403` if protected, `409` if a folder isn't empty or something in it
can't be deleted.

### POST /api/fs/mkdir?vol=&path= *(header)*

Creates the folder `path`. Its parent must exist (`404` otherwise). The new
name must be plain ASCII without `/ \ : * ? " < > |` and must not start with
a space or end with a space or dot (`400`). Errors: `409` if something of that
name exists, `403` if protected.

### POST /api/fs/rename?vol=&path=&to= *(header)*

Renames `path` to `to`, a bare name in the same folder, with the same name
rules as mkdir. Changing only the case of a name is allowed. Errors: `404` if
not found, `409` if `to` is taken, `403` if either name is protected.

### POST /api/fs/autostart?vol=&path=

Autostarts the file, as Autostart in the menu does: a disk or tape image is
attached and its first program run, a PRG is loaded and run, and on the C64
and C128 a `.crt` cartridge is attached. The machine is reset first. The
accepted extensions are in `caps.run` (`400` for others). Queued: `202`.
Errors: `404` if not found.

### POST /api/drive/attach?unit=&vol=&path= *(header, since 5.5.4)*

Attaches the disk image to drive `unit` (8 to 11) without a reset or
autostart, as the menu's Attach Disk does. Use it to change disks while a
program is running. Any image already in that drive is replaced. The
emulator decides whether it can use the file. Afterwards, check `drives` in
`GET /api/status`: on failure the drive stays empty. The drive itself must be
enabled in the menu for programs to see the disk. Queued: `202`. Errors:
`400` for a bad `unit`, `404` if the file doesn't exist, `503` if four drive
or cartridge requests are already waiting (wait and try again).

### POST /api/drive/detach?unit= *(header, since 5.5.4)*

Removes the disk image from drive `unit` (8 to 11), as the menu's Detach
does. Does nothing if the drive is empty. Queued: `202`. Errors: `400` for a
bad `unit`, `503` as for attach.

Drive requests run in the order they were sent, so a detach followed by an
attach is safe to send back to back.

### POST /api/cart/detach *(header, since 5.5.4)*

Removes the cartridge, as the menu's Detach cartridge does; on the Plus/4,
every cartridge slot is emptied. Like that menu item, this can reset the
machine: VICE does so when its *CartridgeReset* setting is on, which is the
default, and Plus4Emu always does. `cart` in `GET /api/status` then shows
`""`. Only available where `caps.cart_detach` is `true`; elsewhere the
answer is `501`. Queued: `202`. Errors: `503` as for attach.

### POST /api/reset

Hard resets the emulated machine; BMC64 itself keeps running. Queued: `202`.

### POST /api/screen-capture *(header, since 5.6.1)*

Saves the emulator's picture, as it is shown on screen but before scaling, as
a PNG in `/screencaptures/<machine>/` on the SD card (`C64`, `C128`, `VIC20`,
`PLUS4` or `PET`), like the *Screen Capture* function. On a C128 it is the
active display. Unlike the queued calls, this one waits for the file (up to
5 seconds) and answers `200` with where it is:

```json
{"ok": true, "vol": "SD", "path": "/screencaptures/C64/000001-c64.png",
 "name": "000001-c64.png"}
```

Errors: `409` while another screen capture is being taken, `500` if it could
not be saved (the log says why), `504` if the emulator didn't take it in time.

### POST /api/reboot, POST /api/shutdown *(header)*

Writes out any changed disk images, then restarts BMC64 or powers off the
Pi. Queued: `202`. After a shutdown the device stops answering.

### GET /api/profiles/files

The text of every profile file in one reply (see [PROFILES.md](PROFILES.md)):

```json
{"vol": "SD", "folder": true, "ids": ["geos"], "truncated": false,
 "files": {"/profiles/active.txt": "...", "/profiles/geos/vice.ini": "..."}}
```

### POST /api/profiles/start?id=&once= *(header)*

Restarts BMC64 into profile `id` (`main` or a profile folder name: 1 to 32
lowercase letters, digits and `-`). `once=1` starts it for this session only,
as Start once in the menu does; the next power-on is back on the previous
profile. Queued: `202`. If it can't start, `profile_error` in
status says why. Errors: `400` for a bad id.

### POST /api/webui/disable

Stops the Web UI until BMC64 next boots. Answers `200`, then the device stops
listening.

## For BMC64 developers

- `WEBUI_API_VERSION` in [src/webui/webui.cpp](../src/webui/webui.cpp) is the
  number status reports. Raise it only for a breaking change (see
  [Versioning](#versioning)), and list the change in the CHANGELOG.
- Update this page in the same change as any endpoint, parameter or field,
  and mark additions with the release they arrive in.
- [src/webui/assets/js/api.js](../src/webui/assets/js/api.js) is the
  reference client and `tools/webui_dev_server.py` mocks every endpoint (see
  [WEBUI.md](WEBUI.md#local-preview-server)). Keep both in step with this
  page.
