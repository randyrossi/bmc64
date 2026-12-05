//
// webui_screen_capture.cpp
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
// See webui_screen_capture.h.
//

#include "webui_screen_capture.h"
#include "webui.h"

#if BMC64_WEBUI

#include "webui_http.h"
#include "../screen_capture/screen_capture.h"

#include <circle/logger.h>
#include <circle/net/socket.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/types.h>

#include <stdio.h>
#include <string.h>

using webhttp::SendResponse;
using webhttp::SendText;

void WebUiScreenCapture(CSocket *socket) {
  if (!screen_capture_request()) {
    SendText(socket, 409, "Conflict",
             "a screen capture is already in progress\n");
    return;
  }

  // The emulator main loop takes it after the next frame (or at once while
  // the menu is open).
  char path[SCREEN_CAPTURE_PATH_MAX];
  const u64 start = CTimer::GetClockTicks64();
  enum screen_capture_result result;
  do {
    int timeout = CTimer::GetClockTicks64() - start >= 5 * CLOCKHZ;
    result = screen_capture_collect(path, timeout);
    if (result == SCREEN_CAPTURE_PENDING) {
      CScheduler::Get()->MsSleep(20);
    }
  } while (result == SCREEN_CAPTURE_PENDING);

  if (result == SCREEN_CAPTURE_SAVED) {
    // The path has only digits, letters, '-', '.' and '/'.
    const char *name = strrchr(path, '/') + 1;
    char body[SCREEN_CAPTURE_PATH_MAX * 2 + 64];
    int n = snprintf(body, sizeof(body),
                     "{\"ok\":true,\"vol\":\"SD\",\"path\":\"%s\","
                     "\"name\":\"%s\"}",
                     path, name);
    SendResponse(socket, 200, "OK", "application/json", body, (unsigned)n);
    CLogger::Get()->Write("webui", LogNotice,
                          "Screen capture %s taken via web UI", path);
  } else if (result == SCREEN_CAPTURE_TIMED_OUT) {
    SendText(socket, 504, "Gateway Timeout",
             "screen capture timed out; check the Screen Captures page\n");
  } else {
    SendText(socket, 500, "Internal Server Error",
             "could not save the screen capture; see the log\n");
  }
}

#endif
