// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include "../config.h"
#include "../Health.h"
#include "GfxDisplay.h"

// 0.96" 128x64 monochrome OLED over I2C.
class DisplaySSD1306 : public GfxDisplay {
  Adafruit_SSD1306 oled;
  uint16_t fg(Style s) const override { return (s == Style::WARN || s == Style::ALERT) ? 0 : 1; }
  uint16_t bg(Style s) const override { return (s == Style::WARN || s == Style::ALERT) ? 1 : 0; }

 public:
  DisplaySSD1306() : oled(128, 64, &Wire, -1) {}
  const char* name() const override { return "SSD1306 128x64"; }
  bool isColor() const override { return false; }

  bool begin() override {
    // The library's begin() never fails on a missing device, so probe the bus first.
    if (!Health::i2cPresent(I2C_ADDR_OLED)) return false;
    // periphBegin=false: Wire is already started with our custom pins.
    if (!oled.begin(SSD1306_SWITCHCAPVCC, I2C_ADDR_OLED, true, false)) return false;
    g = &oled;
    oled.clearDisplay();
    oled.display();
    return true;
  }
  void present() override { oled.display(); }
  void setBrightness(uint8_t v) override {
    oled.ssd1306_command(SSD1306_SETCONTRAST);
    oled.ssd1306_command(v);
  }
};
