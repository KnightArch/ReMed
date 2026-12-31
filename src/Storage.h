// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include "config.h"
#include "Health.h"

struct Med {
  char name[MED_NAME_LEN + 1];
  uint8_t qty;
  uint8_t hour, minute;   // local time
  uint8_t days;           // bit0 = Sunday ... bit6 = Saturday
  bool enabled;
  uint32_t since;         // UTC when created/edited: older scheduled times are ignored
  uint32_t handled;       // UTC of the last scheduled dose that was taken or marked missed
  uint32_t lastTaken;     // UTC of the last confirmation
};

struct Settings {
  int16_t tzMin = -180;                  // offset from UTC in minutes (see TimeZones.h)
  char tzId[32] = "America/Sao_Paulo";   // preset id, "" = manual offset
  bool sound = true;
  bool wifiOn = true;
  uint8_t rotation = DISPLAY_ROTATION;   // 0..3
  bool brightAuto = true;                // true = follow the light sensor
  uint8_t brightPct = 100;               // manual brightness, 10..100 %
  uint16_t alertModerateMin = DEFAULT_MODERATE_MIN;   // minutes late
  uint16_t alertSevereMin   = DEFAULT_SEVERE_MIN;
  uint16_t alertMissedMin   = DEFAULT_MISSED_MIN;
  uint16_t snoozeMin        = DEFAULT_SNOOZE_MIN;
  char ssid[33] = {0};
  char pass[65] = {0};    // stored in clear text in flash
};

struct LogEntry {
  uint32_t t;
  char kind;              // 'T' taken, 'M' missed
  char name[MED_NAME_LEN + 1];
};

class Storage {
 public:
  Med meds[MAX_MEDS];
  uint8_t count = 0;
  Settings cfg;

  bool begin(Health& h);              // never fails hard: falls back to RAM only
  bool ok() const { return fsOk; }
  bool saveMeds();
  bool saveSettings();
  int addMed(uint32_t nowUtc);        // returns index or -1 when full
  void removeMed(uint8_t i);
  void sortByTime();
  void logEvent(uint32_t t, char kind, const char* name);
  int recentLog(LogEntry* out, int maxN);   // newest first, maxN <= 16

 private:
  bool fsOk = false;
  bool loadMeds();
  void loadSettings();
};
