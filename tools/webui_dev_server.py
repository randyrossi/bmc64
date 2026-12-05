#!/usr/bin/env python3
#
# webui_dev_server.py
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

"""Local preview server for the BMC64 web UI.

Serves src/webui/assets/ exactly as the on-device server would (root
paths like /style.css and /js/app.js resolve), plus mock implementations of
the /api/* endpoints so the dashboard and file browser actually work
without a Raspberry Pi.

    python3 tools/webui_dev_server.py            # http://localhost:8000
    python3 tools/webui_dev_server.py --root ~/  # browse a real folder
    python3 tools/webui_dev_server.py --no-watch # disable live reload
    python3 tools/webui_dev_server.py --running geos  # pretend a profile runs

    # A pretend SD card with a profile for every machine (Profiles page):
    python3 tools/webui_dev_server.py --root tools/webui_test/sdcard --running geos

With live reload on (default) the browser refreshes whenever a file in
src/webui/assets/ changes, so you can edit and watch side by side.

Before serving, the tests in tools/webui_test/ are run (needs Node.js 22.12+
on PATH; `source get_gnu_toolchain.sh` first if you don't have one). A
failure refuses to start, printing what failed. Pass --skip-tests to start
anyway; a missing Node.js only prints a warning and does not block starting.
"""

import argparse
import base64
import datetime as _dt
import json
import os
import posixpath
import re
import shutil
import subprocess
import sys
import time
import urllib.parse
import zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSET_DIR = os.path.join(REPO_ROOT, "src", "webui", "assets")
WEBUI_TEST_RUNNER = os.path.join(REPO_ROOT, "tools", "webui_test", "run_tests.mjs")


def run_webui_tests():
    """Runs tools/webui_test/ under Node.js. Returns True unless the tests
    ran and failed (a missing/too-old Node.js only warns and returns True,
    same as it not blocking a dev preview)."""
    node = shutil.which("node")
    if not node:
        print("  tests  : SKIPPED (no Node.js on PATH; source get_gnu_toolchain.sh)")
        return True
    print("  tests  : running tools/webui_test/ ...")
    result = subprocess.run([node, WEBUI_TEST_RUNNER], cwd=REPO_ROOT)
    if result.returncode == 0:
        return True
    if result.returncode == 2:
        print("  tests  : SKIPPED (%s)" % node)
        return True
    print("Web UI tests failed; not starting. Pass --skip-tests to start anyway.")
    return False

CONTENT_TYPES = {
    ".html": "text/html; charset=utf-8",
    ".js": "application/javascript; charset=utf-8",
    ".css": "text/css; charset=utf-8",
    ".json": "application/json",
    ".png": "image/png",
    ".svg": "image/svg+xml",
    ".ico": "image/x-icon",
}

RELOAD_SNIPPET = """
<script>
(function () {
  var last = null;
  setInterval(function () {
    fetch("/__version", { cache: "no-store" })
      .then(function (r) { return r.text(); })
      .then(function (v) {
        if (last === null) { last = v; }
        else if (v !== last) { location.reload(); }
      })
      .catch(function () {});
  }, 700);
})();
</script>
"""

# Largest file the editor will open or save (matches webui_fs.cpp).
EDIT_MAX = 256 * 1024

ARGS = None


def assets_version():
    newest = 0.0
    for folder, _dirs, names in os.walk(ASSET_DIR):
        for name in names:
            newest = max(newest, os.path.getmtime(os.path.join(folder, name)))
    return "%.3f" % newest


def safe_join(root, rel):
    rel = urllib.parse.unquote(rel or "/")
    parts = [p for p in rel.split("/") if p not in ("", ".")]
    if any(p == ".." for p in parts):
        return None
    return os.path.join(root, *parts)


BAD_NAME_TEXT = ("invalid name: use plain ASCII without / \\ : * ? \" < > |, and no "
                 "leading space or trailing space or dot\n")


def valid_entry_name(name):
    """Same rule as IsValidEntryName in webui_fs.cpp."""
    if not name or len(name) > 200:
        return False
    if name[0] == " " or name[-1] in " .":
        return False
    return all(0x20 <= ord(c) < 0x7F and c not in '/\\:*?"<>|' for c in name)


def iso(ts):
    return _dt.datetime.fromtimestamp(ts).strftime("%Y-%m-%dT%H:%M:%S")


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *a):
        sys.stderr.write("  %s\n" % (fmt % a))

    # -- helpers ----------------------------------------------------------

    def _send(self, code, body, ctype="text/plain; charset=utf-8", extra=None):
        if isinstance(body, str):
            body = body.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        for k, v in (extra or {}).items():
            self.send_header(k, v)
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(body)

    def _json(self, code, obj):
        self._send(code, json.dumps(obj), "application/json")

    # -- auth ---------------------------------------------------------

    def _check_auth(self):
        if not ARGS.pin:
            return True
        hdr = self.headers.get("Authorization", "")
        if hdr.startswith("Basic "):
            try:
                decoded = base64.b64decode(hdr[6:]).decode("utf-8", "replace")
                if decoded.split(":", 1)[-1] == ARGS.pin:
                    return True
            except Exception:
                pass
        try:
            self._drain_body()
        except Exception:
            pass
        self.send_response(401)
        self.send_header(
            "WWW-Authenticate",
            'Basic realm="BMC64 Web UI - any username, PIN as password"')
        self.send_header("Content-Type", "text/plain; charset=utf-8")
        self.send_header("Content-Length", "0")
        self.end_headers()
        return False

    # -- routing --------------------------------------------------------

    def do_GET(self):
        if self._check_auth():
            self.route()

    def do_HEAD(self):
        if self._check_auth():
            self.route()

    def do_POST(self):
        if not self._check_auth():
            return
        parsed = urllib.parse.urlparse(self.path)
        path = parsed.path
        if path in ("/api/reboot", "/api/shutdown"):
            self._drain_body()
            # Same cross-site protection as the device.
            if not self.headers.get("X-BMC64-Web"):
                return self._send(403, "missing X-BMC64-Web header\n")
            sys.stderr.write("  [mock] %s (no-op)\n" % path)
            return self._json(202, {"ok": True})
        if path == "/api/reset":
            self._drain_body()
            sys.stderr.write("  [mock] /api/reset (no-op)\n")
            return self._json(202, {"ok": True})
        if path == "/api/profiles/start":
            self._drain_body()
            return self.api_profiles_start(parsed.query)
        if path == "/api/webui/disable":
            self._drain_body()
            sys.stderr.write("  [mock] /api/webui/disable - stopping server\n")
            self._json(200, {"ok": True})
            import threading
            threading.Thread(target=self.server.shutdown, daemon=True).start()
            return
        if path == "/api/fs/upload":
            return self.api_fs_upload(parsed.query)
        if path == "/api/fs/save":
            return self.api_fs_save(parsed.query)
        if path == "/api/fs/delete":
            return self.api_fs_delete(parsed.query)
        if path == "/api/fs/mkdir":
            return self.api_fs_mkdir(parsed.query)
        if path == "/api/fs/rename":
            return self.api_fs_rename(parsed.query)
        if path == "/api/fs/autostart":
            return self.api_fs_autostart(parsed.query)
        if path in ("/api/drive/attach", "/api/drive/detach",
                    "/api/cart/detach"):
            return self.api_media(path, parsed.query)
        if path == "/api/screen-capture":
            self._drain_body()
            return self.api_screen_capture()
        return self._send(404, "not found\n")

    @staticmethod
    def _capture_png():
        """A 384x272 picture in the C64's 16 colours: a border and bars."""
        colours = [0x000000, 0xffffff, 0x880000, 0xaaffee, 0xcc44cc, 0x00cc55,
                   0x0000aa, 0xeeee77, 0xdd8855, 0x664400, 0xff7777, 0x333333,
                   0x777777, 0xaaff66, 0x0088ff, 0xbbbbbb]
        width, height = 384, 272
        rows = bytearray()
        for y in range(height):
            rows.append(0)  # filter: none
            for x in range(width):
                border = x < 32 or x >= 352 or y < 36 or y >= 236
                rows.append(14 if border else 6 + ((x - 32) // 20) % 10)

        def chunk(kind, data):
            body = kind + data
            return (len(data).to_bytes(4, "big") + body +
                    zlib.crc32(body).to_bytes(4, "big"))
        plte = b"".join(c.to_bytes(3, "big") for c in colours)
        ihdr = width.to_bytes(4, "big") + height.to_bytes(4, "big") + bytes([8, 3, 0, 0, 0])
        return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"PLTE", plte) +
                chunk(b"IDAT", zlib.compress(bytes(rows))) + chunk(b"IEND", b""))

    def api_screen_capture(self):
        """Like the device (webui_screen_capture.cpp): saves a numbered PNG
        in /screencaptures/C64/ under --root."""
        if self.headers.get("X-BMC64-Web") != "1":
            return self._send(403, "missing X-BMC64-Web header\n")
        folder = os.path.join(ARGS.root, "screencaptures", "C64")
        os.makedirs(folder, exist_ok=True)
        numbers = [int(n[:6]) for n in os.listdir(folder)
                   if re.fullmatch(r"\d{6}-.+\.png", n, re.I)]
        name = "%06d-c64.png" % (max(numbers, default=0) + 1)
        with open(os.path.join(folder, name), "xb") as f:
            f.write(self._capture_png())
        sys.stderr.write("  [mock] /api/screen-capture saved %s\n" % name)
        return self._json(200, {"ok": True, "vol": "SD",
                                "path": "/screencaptures/C64/" + name,
                                "name": name})

    def _drain_body(self):
        length = int(self.headers.get("Content-Length") or 0)
        while length > 0:
            chunk = self.rfile.read(min(length, 65536))
            if not chunk:
                break
            length -= len(chunk)

    def route(self):
        parsed = urllib.parse.urlparse(self.path)
        path = parsed.path
        query = parsed.query

        if path == "/__version":
            return self._send(200, assets_version())
        if path == "/api/status":
            return self.api_status()
        if path == "/api/volumes":
            return self.api_volumes()
        if path == "/api/fs/list":
            return self.api_fs_list(query)
        if path == "/api/fs/download":
            return self.api_fs_download(query)
        if path == "/api/profiles/files":
            return self.api_profiles_files()
        if path.startswith("/api/"):
            return self._send(404, "unknown mock endpoint\n")
        return self.static(path)

    # -- static assets -------------------------------------------------

    def static(self, path):
        if path in ("/", "/index.html"):
            with open(os.path.join(ASSET_DIR, "index.html"), "rb") as fh:
                html = fh.read().decode("utf-8")
            if ARGS.watch:
                html = html.replace("</body>", RELOAD_SNIPPET + "</body>", 1)
            return self._send(200, html, CONTENT_TYPES[".html"])

        name = posixpath.normpath(path).lstrip("/")
        full = os.path.join(ASSET_DIR, name)
        if not full.startswith(ASSET_DIR) or not os.path.isfile(full):
            return self._send(404, "not found\n")
        ext = os.path.splitext(full)[1].lower()
        with open(full, "rb") as fh:
            self._send(200, fh.read(),
                       CONTENT_TYPES.get(ext, "application/octet-stream"))

    # -- mock API -----------------------------------------------------

    # A pretend restart: /api/status fails until RESTART_UNTIL, and the
    # uptime counts from BOOT_TIME.
    RESTART_UNTIL = 0.0
    BOOT_TIME = time.time() - 8123
    PROFILE_ERROR = ""
    # What /api/drive/attach put in drives 8-11: unit -> (vol, path), and
    # the cartridge a .crt autostart attached: (vol, path) or None.
    DRIVES = {}
    CART = None

    def api_media(self, path, query):
        """Like the device's /api/drive/attach, /api/drive/detach and
        /api/cart/detach (webui.cpp): the drives show up in /api/status."""
        self._drain_body()
        if self.headers.get("X-BMC64-Web") != "1":
            return self._send(403, "missing X-BMC64-Web header\n")
        if path == "/api/cart/detach":
            type(self).CART = None
            sys.stderr.write("  [mock] cartridge detached\n")
            return self._json(202, {"ok": True})
        q = urllib.parse.parse_qs(query)
        unit = (q.get("unit") or [""])[0]
        if not re.fullmatch(r"[0-9]{1,2}", unit) or not 8 <= int(unit) <= 11:
            return self._send(400, "unit must be 8 to 11\n")
        unit = int(unit)
        if path == "/api/drive/detach":
            type(self).DRIVES.pop(unit, None)
            sys.stderr.write("  [mock] drive %d detached\n" % unit)
            return self._json(202, {"ok": True})
        rel = (q.get("path") or [""])[0]
        target = safe_join(ARGS.root, rel)
        if target is None or rel in ("", "/"):
            return self._send(400, "bad path\n")
        if not os.path.isfile(target):
            return self._send(404, "no such file\n")
        vol = (q.get("vol") or ["SD"])[0] or "SD"
        type(self).DRIVES[unit] = (vol, "/" + rel.lstrip("/"))
        sys.stderr.write("  [mock] drive %d <- %s\n" % (unit, target))
        return self._json(202, {"ok": True})

    def api_profiles_start(self, query):
        if self.headers.get("X-BMC64-Web") != "1":
            return self._send(403, "missing X-BMC64-Web header\n")
        q = urllib.parse.parse_qs(query)
        pid = (q.get("id") or [""])[0]
        once = (q.get("once") or ["0"])[0] == "1"
        if not re.fullmatch(r"[a-z0-9-]{1,32}", pid):
            return self._send(400, "bad profile id\n")
        cls = type(self)
        cls.PROFILE_ERROR = ""
        profiles = os.path.join(ARGS.root, "profiles")
        if pid != "main" and not os.path.isfile(
                os.path.join(profiles, pid, "profile.txt")):
            cls.PROFILE_ERROR = "Can't start this profile"
            return self._json(202, {"ok": True})
        # Like profiles_switch_to() / profiles_start_once(): active.txt.
        active = os.path.join(profiles, "active.txt")
        lines = []
        if os.path.isfile(active):
            with open(active) as fh:
                lines = [l for l in fh.read().splitlines()
                         if l.partition("=")[0].strip() not in ("once",)
                         and (once or l.partition("=")[0].strip() != "profile")]
        lines.insert(0, ("once=" if once else "profile=") + pid)
        if once and not any(l.startswith("profile=") for l in lines):
            lines.insert(0, "profile=main")
        os.makedirs(profiles, exist_ok=True)
        with open(active, "w") as fh:
            fh.write("\n".join(lines) + "\n")
        ARGS.running = pid
        cls.RESTART_UNTIL = time.time() + 4
        cls.BOOT_TIME = cls.RESTART_UNTIL
        sys.stderr.write("  [mock] restarting into %s%s\n"
                         % (pid, " (once)" if once else ""))
        return self._json(202, {"ok": True})

    def api_profiles_files(self):
        """Like WebUiProfileFiles (webui_profiles.cpp): every profile file's
        text in one answer."""
        def is_profile_file(folder, name):
            # Same rule as IsProfileFilePath in webui_fs.cpp.
            lower = name.lower()
            if folder == "main":
                return len(lower) > 4 and lower.endswith(".txt")
            return (lower in ("profile.txt", "vice.ini", "settings.txt")
                    or (lower.startswith("settings-") and lower.endswith(".txt")))

        profiles = os.path.join(ARGS.root, "profiles")
        folder = os.path.isdir(profiles)
        ids, files, truncated = [], {}, False

        def add(rel):
            full = os.path.join(ARGS.root, *rel.strip("/").split("/"))
            if os.path.isfile(full) and os.path.getsize(full) <= 64 * 1024:
                with open(full, "rb") as fh:
                    files[rel] = fh.read().decode("utf-8", "replace")

        def add_folder(name):
            for entry in sorted(os.listdir(os.path.join(profiles, name))):
                if entry.isascii() and is_profile_file(name, entry):
                    add("/profiles/%s/%s" % (name, entry))

        if folder:
            for name in sorted(os.listdir(profiles)):
                if (os.path.isdir(os.path.join(profiles, name)) and name != "main"
                        and re.fullmatch(r"[a-z0-9-]{1,32}", name)):
                    if len(ids) == 256:
                        truncated = True
                        break
                    ids.append(name)
            add("/profiles/active.txt")
            if os.path.isdir(os.path.join(profiles, "main")):
                add_folder("main")
            for name in ids:
                add_folder(name)
        self._json(200, {"vol": "SD", "folder": folder, "ids": ids,
                         "truncated": truncated, "files": files})

    def api_status(self):
        if time.time() < type(self).RESTART_UNTIL:
            return self._send(503, "restarting\n")
        # Nothing is really running here, so there's no running profile
        # unless --running pretends one is.
        profile = {}
        if ARGS.running:
            name = "Main" if ARGS.running == "main" else ARGS.running
            try:
                with open(os.path.join(ARGS.root, "profiles", ARGS.running,
                                       "profile.txt")) as fh:
                    for line in fh:
                        key, _, value = line.partition("=")
                        if key.strip() == "name":
                            name = value.strip()
            except OSError:
                pass
            profile = {
                "profile_id": ARGS.running,
                "profile_name": name,
                "profiles_in_use": os.path.isfile(
                    os.path.join(ARGS.root, "profiles", "active.txt")),
            }
        drives = [{"unit": u, "vol": type(self).DRIVES.get(u, ("", ""))[0],
                   "path": type(self).DRIVES.get(u, ("", ""))[1]}
                  for u in range(8, 12)]
        self._json(200, {
            "api_version": 1,
            "hostname": "bmc64-dev",
            "version": "5.1.2",
            "machine": "C64",
            "model": "Raspberry Pi 3 Model B (dev mock)",
            "ip": "127.0.0.1",
            "net_status": 13,
            "net_text": "connected (Wi-Fi)",
            "uptime_secs": int(time.time() - type(self).BOOT_TIME),
            "soc_temp_c": 48.6,
            "throttled": int(ARGS.throttled, 0),
            **profile,
            "profile_error": type(self).PROFILE_ERROR,
            "caps": {
                "settings": "/settings.txt",
                "run": ["d64", "d71", "d81", "d82", "g64", "x64", "t64",
                        "tap", "prg", "p00", "crt"],
                "basic": "v2",
                "c64_section": "C64",
                "cart_detach": True,
            },
            "drives": drives,
            "cart": {"vol": (type(self).CART or ("", ""))[0],
                     "path": (type(self).CART or ("", ""))[1]},
        })

    def api_volumes(self):
        usage = os.statvfs(ARGS.root)
        total_kb = usage.f_blocks * usage.f_frsize // 1024
        free_kb = usage.f_bavail * usage.f_frsize // 1024
        self._json(200, {"volumes": [{
            "id": "SD", "kind": "sdcard",
            "total_kb": total_kb, "free_kb": free_kb,
        }]})

    def api_fs_list(self, query):
        q = urllib.parse.parse_qs(query)
        rel = (q.get("path") or ["/"])[0]
        target = safe_join(ARGS.root, rel)
        if target is None or not os.path.isdir(target):
            return self._send(404, "no such directory\n")
        entries = []
        dir_parts = [p for p in rel.split("/") if p not in ("", ".")]
        for name in sorted(os.listdir(target)):
            p = os.path.join(target, name)
            try:
                st = os.stat(p)
            except OSError:
                continue
            is_dir = os.path.isdir(p)
            entry = {
                "name": name,
                "size": 0 if is_dir else st.st_size,
                "dir": is_dir,
                "mtime": iso(st.st_mtime),
            }
            if (not is_dir and st.st_size <= EDIT_MAX
                    and self.is_editable(dir_parts + [name])):
                entry["edit"] = True
            if self.is_protected(dir_parts + [name]):
                entry["protected"] = True
            entries.append(entry)
            if len(entries) >= 6000:
                break
        self._json(200, {
            "vol": "SD",
            "path": "/" + "/".join(p for p in rel.split("/") if p not in ("", ".")),
            "entries": entries,
            "truncated": False,
        })

    def api_fs_download(self, query):
        q = urllib.parse.parse_qs(query)
        rel = (q.get("path") or [""])[0]
        target = safe_join(ARGS.root, rel)
        if target is None or not os.path.isfile(target):
            return self._send(404, "cannot open file\n")
        with open(target, "rb") as fh:
            data = fh.read()
        self._send(200, data, "application/octet-stream", {
            "Content-Disposition": 'attachment; filename="%s"'
                                   % os.path.basename(target),
        })

    # Same lists as webui_fs.cpp: upload/delete refuse PROTECTED, and only the
    # editor's save endpoint may change EDITABLE files (root folder only),
    # keyboard mapping files (*.vkm, any folder) or profile files.
    CONFIG_FILES = {
        "settings.txt", "settings-c128.txt", "settings-vic20.txt",
        "settings-plus4.txt", "settings-plus4emu.txt", "settings-pet.txt",
        "wpa_supplicant.conf", "cmdline.txt", "config.txt", "machines.txt",
    }
    PROTECTED = CONFIG_FILES | {"bmc64.log"}
    EDITABLE = CONFIG_FILES | {"vice.ini"}

    @classmethod
    def is_protected(cls, parts):
        """parts: the path segments below --root, the name last. The entries
        the device will not rename or delete."""
        return bool(parts) and (parts[0].lower() == "firmware"
                                or parts[-1].lower() in cls.PROTECTED)

    @classmethod
    def is_editable(cls, parts):
        """parts: the path segments below --root, the file name last."""
        name = parts[-1].lower() if parts else ""
        if name.endswith(".vkm") and len(name) > 4:
            return True
        return (len(parts) == 1 and name in cls.EDITABLE) or cls.is_profile_file(parts)

    @staticmethod
    def is_profile_file(parts):
        """IsProfileFilePath(): /profiles/active.txt, /profiles/main/*.txt and
        each profile's profile.txt, settings.txt and vice.ini."""
        lower = [p.lower() for p in parts]
        if not lower or lower[0] != "profiles":
            return False
        if len(lower) == 2:
            return lower[1] == "active.txt"
        if len(lower) != 3:
            return False
        if lower[1] == "main":
            return len(lower[2]) > 4 and lower[2].endswith(".txt")
        return (lower[2] in ("profile.txt", "vice.ini")
                or (lower[2].startswith("settings") and lower[2].endswith(".txt")))

    def api_fs_upload(self, query):
        length = self.headers.get("Content-Length")
        if length is None:
            self._drain_body()
            return self._send(411, "Content-Length header required\n")
        length = int(length)
        q = urllib.parse.parse_qs(query)
        rel = (q.get("path") or [""])[0]
        target = safe_join(ARGS.root, rel)
        if target is None or rel in ("", "/"):
            self._drain_body()
            return self._send(400, "bad path\n")
        parts = [p for p in rel.split("/") if p not in ("", ".")]
        if (parts and parts[0].lower() == "firmware") or \
           os.path.basename(target).lower() in self.PROTECTED:
            self._drain_body()
            return self._send(403, "that path is protected\n")
        if os.path.isdir(target):
            self._drain_body()
            return self._send(409, "target is a directory\n")
        overwrite = (q.get("overwrite") or ["0"])[0] == "1"
        if os.path.exists(target) and not overwrite:
            self._drain_body()
            return self._send(409, "file exists\n")

        os.makedirs(os.path.dirname(target), exist_ok=True)
        tmp = target + ".part"
        got = 0
        try:
            with open(tmp, "wb") as fh:
                while got < length:
                    chunk = self.rfile.read(min(length - got, 65536))
                    if not chunk:
                        break
                    fh.write(chunk)
                    got += len(chunk)
        except OSError as e:
            if os.path.exists(tmp):
                os.remove(tmp)
            return self._send(507, "write failed: %s\n" % e)
        if got != length:
            os.remove(tmp)
            return self._send(400, "upload truncated\n")
        os.replace(tmp, target)
        # Like the device: keep the file's original (local) modified time.
        mtime = (q.get("mtime") or [""])[0]
        try:
            ts = _dt.datetime.strptime(mtime, "%Y-%m-%dT%H:%M:%S").timestamp()
            os.utime(target, (ts, ts))
        except (ValueError, OverflowError, OSError):
            pass
        sys.stderr.write("  [mock] uploaded %s (%d bytes)\n" % (target, got))
        self._json(200, {"ok": True, "size": got})

    def api_fs_save(self, query):
        if not self.headers.get("X-BMC64-Web"):
            self._drain_body()
            return self._send(403, "missing X-BMC64-Web header\n")
        length = self.headers.get("Content-Length")
        if length is None:
            self._drain_body()
            return self._send(411, "Content-Length header required\n")
        length = int(length)
        q = urllib.parse.parse_qs(query)
        rel = (q.get("path") or [""])[0]
        target = safe_join(ARGS.root, rel)
        parts = [p for p in rel.split("/") if p not in ("", ".")]
        if target is None or not self.is_editable(parts):
            self._drain_body()
            return self._send(403, "that file cannot be edited\n")
        if length > EDIT_MAX:
            self._drain_body()
            return self._send(413, "file too large to edit\n")
        if os.path.isdir(target):
            self._drain_body()
            return self._send(409, "target is a directory\n")

        data = self.rfile.read(length)
        if len(data) != length:
            return self._send(400, "upload truncated\n")
        if b"\0" in data:
            return self._send(400, "not a text file\n")

        # Same .part / .bak dance as the device.
        tmp = target + ".part"
        with open(tmp, "wb") as fh:
            fh.write(data)
        if os.path.exists(target):
            os.replace(target, target + ".bak")
        os.replace(tmp, target)
        sys.stderr.write("  [mock] saved %s (%d bytes)\n" % (target, length))
        self._json(200, {"ok": True, "size": length})

    def api_fs_autostart(self, query):
        self._drain_body()
        q = urllib.parse.parse_qs(query)
        rel = (q.get("path") or [""])[0]
        target = safe_join(ARGS.root, rel)
        if target is None or rel in ("", "/"):
            return self._send(400, "bad path\n")
        ext = os.path.splitext(target)[1].lstrip(".").lower()
        if ext not in ("d64", "d71", "d81", "d82", "g64", "x64", "t64",
                       "tap", "prg", "p00", "crt"):
            return self._send(400, "not an autostartable file type\n")
        if not os.path.isfile(target):
            return self._send(404, "no such file\n")
        if ext == "crt":
            vol = (q.get("vol") or ["SD"])[0] or "SD"
            type(self).CART = (vol, "/" + rel.lstrip("/"))
        sys.stderr.write("  [mock] autostart %s (no-op)\n" % target)
        self._json(202, {"ok": True})

    def api_fs_delete(self, query):
        self._drain_body()
        q = urllib.parse.parse_qs(query)
        rel = (q.get("path") or [""])[0]
        target = safe_join(ARGS.root, rel)
        if target is None or rel in ("", "/"):
            return self._send(400, "bad path\n")
        parts = [p for p in rel.split("/") if p not in ("", ".")]
        if (parts and parts[0].lower() == "firmware") or \
           os.path.basename(target).lower() in self.PROTECTED:
            return self._send(403, "that path is protected\n")
        # Like the device: any "recursive" parameter needs the custom header,
        # and =1 deletes a folder together with its contents.
        if "recursive" in q and not self.headers.get("X-BMC64-Web"):
            return self._send(403, "missing X-BMC64-Web header\n")
        if (q.get("recursive") or [""])[0] == "1" and os.path.isdir(target):
            return self._delete_tree(target)
        try:
            if os.path.isdir(target):
                os.rmdir(target)
            elif os.path.exists(target):
                os.remove(target)
            else:
                return self._send(404, "no such file\n")
        except OSError as e:
            return self._send(409, "cannot delete: %s\n" % e)
        sys.stderr.write("  [mock] deleted %s\n" % target)
        self._json(200, {"ok": True})

    def _delete_tree(self, target):
        """Folder plus contents (the device also stops at 24 levels deep)."""
        removed = sum(len(d) + len(f) for _, d, f in os.walk(target)) + 1
        try:
            shutil.rmtree(target)
        except OSError as e:
            return self._send(409, "could not delete everything: %s\n" % e)
        sys.stderr.write("  [mock] deleted folder tree %s (%d items)\n" % (target, removed))
        self._json(200, {"ok": True})

    def api_fs_mkdir(self, query):
        self._drain_body()
        if not self.headers.get("X-BMC64-Web"):
            return self._send(403, "missing X-BMC64-Web header\n")
        q = urllib.parse.parse_qs(query)
        rel = (q.get("path") or [""])[0]
        target = safe_join(ARGS.root, rel)
        parts = [p for p in rel.split("/") if p not in ("", ".")]
        if target is None or not parts:
            return self._send(400, "bad path\n")
        if not valid_entry_name(parts[-1]):
            return self._send(400, BAD_NAME_TEXT)
        if self.is_protected(parts):
            return self._send(403, "that path is protected\n")
        if os.path.lexists(target):
            return self._send(409, "already exists\n")
        if not os.path.isdir(os.path.dirname(target)):
            return self._send(404, "parent folder not found\n")
        try:
            os.mkdir(target)
        except OSError as e:
            return self._send(500, "cannot create folder: %s\n" % e)
        sys.stderr.write("  [mock] created folder %s\n" % target)
        self._json(200, {"ok": True})

    def api_fs_rename(self, query):
        self._drain_body()
        if not self.headers.get("X-BMC64-Web"):
            return self._send(403, "missing X-BMC64-Web header\n")
        q = urllib.parse.parse_qs(query)
        rel = (q.get("path") or [""])[0]
        new_name = (q.get("to") or [""])[0]
        target = safe_join(ARGS.root, rel)
        parts = [p for p in rel.split("/") if p not in ("", ".")]
        if target is None or not parts:
            return self._send(400, "bad path\n")
        if not valid_entry_name(new_name):
            return self._send(400, BAD_NAME_TEXT)
        if self.is_protected(parts) or self.is_protected(parts[:-1] + [new_name]):
            return self._send(403, "that path is protected\n")
        if not os.path.lexists(target):
            return self._send(404, "no such file\n")
        new_target = os.path.join(os.path.dirname(target), new_name)
        if parts[-1] == new_name:
            return self._json(200, {"ok": True})
        # On the card a change of case only is the same name, not a clash.
        if os.path.lexists(new_target) and not os.path.samefile(target, new_target):
            return self._send(409, "already exists\n")
        try:
            os.rename(target, new_target)
        except OSError as e:
            return self._send(500, "rename failed: %s\n" % e)
        sys.stderr.write("  [mock] renamed %s -> %s\n" % (target, new_target))
        self._json(200, {"ok": True})


def main():
    global ARGS
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--port", type=int, default=8000)
    parser.add_argument("--root", default=REPO_ROOT,
                        help="folder the mock file browser serves (default: repo root)")
    parser.add_argument("--running", default="",
                        help="pretend this profile id (or main) is running")
    parser.add_argument("--throttled", default="0x0",
                        help="mock /get_throttled bitmask, e.g. 0x50000 for past under-voltage")
    parser.add_argument("--pin", default="",
                        help="require this PIN via HTTP Basic Auth (like the device)")
    parser.add_argument("--no-watch", dest="watch", action="store_false",
                        help="disable browser live reload")
    parser.add_argument("--skip-tests", action="store_true",
                        help="start even if tools/webui_test/ fails or can't run")
    ARGS = parser.parse_args()
    ARGS.root = os.path.abspath(os.path.expanduser(ARGS.root))

    if not os.path.isdir(ASSET_DIR):
        sys.exit("asset directory not found: " + ASSET_DIR)

    print("BMC64 web UI dev server")
    # The Update page's settings come from updater.cfg, as in a build.
    subprocess.run([sys.executable,
                    os.path.join(REPO_ROOT, "tools", "update", "updater_cfg.py"),
                    "webui-js"], check=True)
    if not ARGS.skip_tests and not run_webui_tests():
        sys.exit(1)

    server = ThreadingHTTPServer(("0.0.0.0", ARGS.port), Handler)
    print("  assets : %s" % ASSET_DIR)
    print("  browse : %s" % ARGS.root)
    print("  reload : %s" % ("on" if ARGS.watch else "off"))
    print("  pin    : %s" % (ARGS.pin if ARGS.pin else "(none)"))
    print("  open   : http://localhost:%d/" % ARGS.port)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
