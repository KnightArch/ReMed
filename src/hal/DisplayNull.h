// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "IDisplay.h"

// Fallback used when no panel works: everything is a no-op, the rest of the
// firmware (alarms, serial console, OTA) keeps running.
class DisplayNull : public IDisplay {
 public:
  bool begin() override { return true; }
  const char* name() const override { return "SEM DISPLAY"; }
  int width() const override { return 128; }
  int height() const override { return 64; }
  bool isColor() const override { return false; }
  void clear(Style) override {}
  void fillRect(int, int, int, int, Style) override {}
  void text(int, int, const char*, int, Style, bool) override {}
};
