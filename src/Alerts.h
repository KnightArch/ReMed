// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include "config.h"
#include "Storage.h"
#include "Clock.h"
#include "Buzzer.h"

enum class Level : uint8_t { NONE, DUE, MODERATE, SEVERE };

struct Pending {
  int8_t med = -1;
  uint32_t sched = 0;   // UTC of the scheduled dose
  uint32_t late = 0;    // seconds past the scheduled time
  Level level = Level::NONE;
};

class Alerts {
 public:
  void begin(Storage* s, Clock* c, Buzzer* b) { store = s; clock = c; buzzer = b; }
  void update();                       // call every loop (self rate-limited to 1 Hz)
  void refresh() { evaluate(); }       // after the medicine list changed

  Level level() const { return lvl; }
  const Pending& top() const { return top_; }
  uint8_t pendingCount() const { return pendCount; }
  bool snoozed() const { return snoozeUntil > clock->utc(); }

  void confirmTop();                   // "taken"
  void snooze();                       // silence for the configured snooze time
  bool nextDose(uint32_t& whenUtc, int& medIdx) const;

  // Scheduled time (UTC) of med `m` on local day (today + dayOffset), if it runs that weekday.
  static bool occurrence(const Med& m, int tzMin, uint32_t nowUtc, int dayOffset, uint32_t& outUtc);

 private:
  Storage* store = nullptr;
  Clock* clock = nullptr;
  Buzzer* buzzer = nullptr;
  Level lvl = Level::NONE, prevLvl = Level::NONE;
  Pending top_;
  uint8_t pendCount = 0;
  uint32_t lastRun = 0, lastSound = 0, prevSched = 0, snoozeUntil = 0;
  void evaluate();
  void soundLogic(uint32_t now);
};
