// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <RTClib.h>
#include <time.h>
#include "config.h"
#include "Health.h"

enum class TimeSource : uint8_t { NONE, RTC, MANUAL, NTP };

// The system clock (time()) is the working source; the DS3231 keeps it alive
// across power loss. If the RTC is missing the device still works, it just
// needs the time again after every power-off. Everything is stored in UTC;
// tzMin is only applied for display and for medicine schedules (local time).
class Clock {
 public:
  int tzMin = -180;  // minutes from UTC (Brasilia = -180)

  void begin(Health& h, int tz);
  bool valid() const { return time(nullptr) >= (time_t)MIN_VALID_EPOCH; }
  uint32_t utc() const { return (uint32_t)time(nullptr); }
  uint32_t local() const { return (uint32_t)((int64_t)utc() + (int64_t)tzMin * 60); }

  void setUtc(uint32_t t, TimeSource s);
  void setLocal(int y, int mo, int d, int h, int mi);
  void ntpSynced();  // system clock was just set by SNTP: persist it into the RTC

  bool rtcPresent() const { return rtcOk; }
  TimeSource source() const { return src; }
  const char* sourceName() const {
    switch (src) { case TimeSource::RTC: return "RTC"; case TimeSource::MANUAL: return "MANUAL";
                   case TimeSource::NTP: return "NTP"; default: return "NENHUMA"; }
  }
  uint32_t lastSync() const { return lastSyncUtc; }   // UTC of the last time adjustment, 0 = never

  static void breakDown(uint32_t epoch, tm& out) { time_t t = (time_t)epoch; gmtime_r(&t, &out); }

 private:
  RTC_DS3231 rtc;
  bool rtcOk = false;
  TimeSource src = TimeSource::NONE;
  uint32_t lastSyncUtc = 0;
  static void setSystem(uint32_t t);
};
