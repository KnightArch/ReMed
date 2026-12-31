// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// ReMed - central configuration: pins, limits, timings.
#include <Arduino.h>

#define REMED_VERSION "0.1.5"

// ---- Capacity --------------------------------------------------------------
// Raise to 100 if needed: RAM/flash cost is tiny (~100 bytes per medicine).
#ifndef MAX_MEDS
#define MAX_MEDS 10
#endif
constexpr int MED_NAME_LEN = 20;

// ---- Display selection: edit the DISPLAY_DRIVER line below to force a driver ----
#define DISPLAY_AUTO    0
#define DISPLAY_ST7789  1
#define DISPLAY_SSD1306 2
#ifndef DISPLAY_DRIVER
#define DISPLAY_DRIVER DISPLAY_AUTO
#endif

// Default screen rotation on first boot: 0 = normal, 1 = 90, 2 = 180, 3 = 270 degrees.
// Afterwards the choice made in Configuracoes > Tela > Rotacao is saved and wins.
constexpr int DISPLAY_ROTATION = 0;

// ---- Pins (ESP32-S3-DevKitC-1) -----------------------------------------------
// ST7789 on the default FSPI pins. Most 1.3" 240x240 modules have NO CS pin:
// keep PIN_TFT_CS = -1 in that case (the driver then uses SPI mode 3).
constexpr int PIN_TFT_SCK  = 12;
constexpr int PIN_TFT_MOSI = 11;
constexpr int PIN_TFT_DC   = 9;
constexpr int PIN_TFT_RST  = 8;
constexpr int PIN_TFT_CS   = -1;
constexpr int PIN_TFT_BL   = 14;   // backlight (PWM). If BLK is wired to 3V3 this is harmless.

constexpr int PIN_I2C_SDA = 4;     // DS3231, BH1750 and (optional) SSD1306
constexpr int PIN_I2C_SCL = 5;
constexpr uint8_t I2C_ADDR_RTC    = 0x68;
constexpr uint8_t I2C_ADDR_BH1750 = 0x23;
constexpr uint8_t I2C_ADDR_OLED   = 0x3C;

constexpr int PIN_BUZZER = 6;      // signal pin of the buzzer module
// true  = the module sounds when the signal is LOW (PNP transistor): idle level is HIGH
// false = the module sounds when the signal is HIGH (NPN transistor): idle level is LOW
// Wrong value = transistor ON while silent = it gets HOT. Power such modules from 3V3, not 5V.
constexpr bool BUZZER_ACTIVE_LOW = true;

constexpr int PIN_BTN_UP   = 15;   // black
constexpr int PIN_BTN_DOWN = 16;   // black
constexpr int PIN_BTN_OK   = 17;   // green
constexpr int PIN_BTN_BACK = 18;   // red

// LEDC: channels 0/1 share a timer, so the buzzer (tone changes the timer
// frequency) and the backlight must be on different pairs.
constexpr int LEDC_CH_BUZZER    = 0;
constexpr int LEDC_CH_BACKLIGHT = 2;

// ---- Alerts ------------------------------------------------------------------
// Defaults for the values editable in Configuracoes > Alertas (the menu choice is saved in flash).
// A dose that stays unconfirmed is: DUE at its time, MODERATE after DEFAULT_MODERATE_MIN,
// SEVERE after DEFAULT_SEVERE_MIN and logged as MISSED (alert stops) after DEFAULT_MISSED_MIN.
constexpr uint16_t DEFAULT_MODERATE_MIN = 15;
constexpr uint16_t DEFAULT_SEVERE_MIN   = 60;
constexpr uint16_t DEFAULT_MISSED_MIN   = 240;
constexpr uint16_t DEFAULT_SNOOZE_MIN   = 5;
// Seconds per "minute" of the alert settings. 60 = real minutes.
// For bench tests set it to 1 (a 15 "minute" threshold then lasts 15 seconds).
// Always set it back to 60 before a release.
constexpr uint32_t ALERT_UNIT_S = 60;
constexpr uint16_t BUZZER_BASE_HZ = 2700;      // passive 12 mm buzzer; piezo AT-3040 prefers ~4000

// ---- UI ------------------------------------------------------------------------
constexpr uint32_t IDLE_HOME_MS = 60000;   // go back to Home after 60 s without key presses

// ---- Time ----------------------------------------------------------------------
constexpr uint32_t MIN_VALID_EPOCH = 1735689600UL;  // 2025-01-01 00:00 UTC: anything older is "not set"

// ---- NTP check (Configuracoes > Hora > Testar sincronia) -------------------------------
constexpr int32_t  NTP_OK_TOLERANCE_MS  = 2000;   // |offset| <= 2 s            -> green  (synchronized)
constexpr int32_t  NTP_WARN_TOLERANCE_S = 60;     // 2 s < |offset| <= 60 s     -> yellow (small deviation)
                                                  // larger offset or any error -> red    (wrong time / failure)
constexpr uint32_t NTP_TIMEOUT_MS       = 3000;   // wait for each server before trying the next
#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.google.com"
#define NTP_SERVER_3 "a.st1.ntp.br"

// ---- OTA -------------------------------------------------------------------------
// CHANGE THIS and the matching --auth value in platformio.ini.
#define OTA_PASSWORD "remed1234"
#define OTA_HOSTNAME "remed"
