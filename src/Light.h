// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <BH1750.h>
#include "Health.h"

// Ambient light -> display brightness. Without the sensor brightness stays at max.
class Light {
 public:
  void begin(Health& h);
  void update();
  uint8_t brightness() const { return (uint8_t)smooth; }
  bool present() const { return ok; }
  float lux = 0;

 private:
  BH1750 bh;
  Health* hp = nullptr;
  bool ok = false;
  uint8_t fails = 0;
  uint32_t last = 0;
  float smooth = 255;
};
