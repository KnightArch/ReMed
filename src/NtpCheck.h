// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// On-demand NTP check: asks a server for the time WITHOUT touching the clock, reports how far the
// local clock is, and (for "Sincronizar agora") then applies it to the system clock and the RTC.
// The network work runs in its own FreeRTOS task, so the UI never freezes.
#include <Arduino.h>
#include "config.h"
#include "Clock.h"
#include "Net.h"

enum class NtpStatus : uint8_t { IDLE, RUNNING, DONE };
enum class NtpError : uint8_t { NONE, NO_WIFI, DNS, TIMEOUT, BAD_REPLY, BAD_TIME, INTERNAL };
enum class NtpGrade : uint8_t { NONE, GOOD, WARN, BAD };   // green / yellow / red

struct NtpResult {
  bool ok = false;
  NtpError err = NtpError::NONE;
  char server[32] = "";
  int64_t offsetMs = 0;     // server time minus local time
  int32_t rttMs = 0;        // network round trip
  bool applied = false;     // the clock was adjusted from this result
};

class NtpCheck {
 public:
  void begin(Clock* c, Net* n) { clk = c; net = n; }
  bool start(bool apply);          // false if a check is already running
  void poll();                     // call from loop(): logs the result and applies it if requested
  NtpStatus status() const { return st; }
  const NtpResult& result() const { return res; }
  NtpGrade grade() const;
  int serverIndex() const { return srvIdx; }   // 1..serverCount() while running
  static int serverCount();
  static const char* errorText(NtpError e);

 private:
  Clock* clk = nullptr;
  Net* net = nullptr;
  volatile NtpStatus st = NtpStatus::IDLE;
  volatile bool applyWhenDone = false;
  volatile int srvIdx = 0;
  NtpResult res;
  bool handled = true;
  static void taskEntry(void* self);
  void run();
  void finish(const NtpResult& r);
};
