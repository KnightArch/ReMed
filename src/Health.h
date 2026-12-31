// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Arduino.h>

// Hardware self-check registry. Every module reports here; nothing crashes
// when a part is missing, the message just says what to check.
enum HwId : uint8_t { HW_DISPLAY, HW_RTC, HW_LIGHT, HW_STORAGE, HW_BUZZER, HW_WIFI, HW_COUNT };
enum class HwState : uint8_t { UNKNOWN, GOOD, WARN, FAIL, OFF };

struct HwItem {
  const char* label;
  HwState state;
  char msg[256];
};

class Health {
 public:
  Health();
  void set(HwId id, HwState st, const char* fmt, ...);
  const HwItem& get(HwId id) const { return items[id]; }
  bool anyProblem() const;            // any WARN or FAIL
  void printReport(Print& p) const;   // full report with I2C scan (serial command "diag")
  static bool i2cPresent(uint8_t addr);
  static void scanI2C(Print& p);

 private:
  HwItem items[HW_COUNT];
};
