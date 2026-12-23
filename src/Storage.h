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
  int16_t tzMin = -180;
  bool sound = true;
  bool wifiOn = true;
  uint8_t rotation = DISPLAY_ROTATION;   // 0..3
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
