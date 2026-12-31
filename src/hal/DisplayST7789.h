// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <SPI.h>
#include <Adafruit_ST7789.h>
#include "../config.h"
#include "../Pwm.h"
#include "GfxDisplay.h"

// 1.3" IPS 240x240 ST7789 over hardware SPI.
class DisplayST7789 : public GfxDisplay {
  Adafruit_ST7789 tft;

  // RGB565 palette, indexed by Style
  uint16_t fg(Style s) const override {
    static const uint16_t c[] = {0xFFFF, 0x8410, 0x07FF, 0x07E0, 0x0000, 0xFFFF};
    return c[(int)s];
  }
  uint16_t bg(Style s) const override {
    static const uint16_t c[] = {0x0000, 0x0000, 0x0000, 0x0000, 0xFFE0, 0xF800};
    return c[(int)s];
  }

 public:
  DisplayST7789() : tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST) {}
  const char* name() const override { return "ST7789 240x240"; }
  bool isColor() const override { return true; }

  bool begin() override {
    SPI.begin(PIN_TFT_SCK, -1, PIN_TFT_MOSI, PIN_TFT_CS);
    pwmBegin(PIN_TFT_BL, LEDC_CH_BACKLIGHT, 5000, 8);
    pwmDuty(PIN_TFT_BL, LEDC_CH_BACKLIGHT, 255);
    if (PIN_TFT_CS < 0) tft.init(240, 240, SPI_MODE3);  // modules without CS need mode 3
    else tft.init(240, 240);
    tft.setRotation(0);
    tft.fillScreen(0x0000);
    g = &tft;
    return true;  // SPI gives no way to detect the panel
  }
  void setBrightness(uint8_t v) override { pwmDuty(PIN_TFT_BL, LEDC_CH_BACKLIGHT, v); }
};
