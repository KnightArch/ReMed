#pragma once
// ReMed - central configuration: pins, limits, timings.
#include <Arduino.h>

#define REMED_VERSION "0.1.4"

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
constexpr uint32_t ALERT_MODERATE_AFTER_S = 15 * 60;
constexpr uint32_t ALERT_SEVERE_AFTER_S   = 60 * 60;
constexpr uint32_t ALERT_MISSED_AFTER_S   = 4 * 3600;  // after this the dose is logged as missed
constexpr uint32_t SNOOZE_S               = 5 * 60;
constexpr uint16_t BUZZER_BASE_HZ         = 2700;      // passive 12 mm buzzer; piezo AT-3040 prefers ~4000

// ---- UI ------------------------------------------------------------------------
constexpr uint32_t IDLE_HOME_MS = 60000;   // go back to Home after 60 s without key presses

// ---- Time ----------------------------------------------------------------------
constexpr uint32_t MIN_VALID_EPOCH = 1735689600UL;  // 2025-01-01 00:00 UTC: anything older is "not set"

// ---- OTA -------------------------------------------------------------------------
// CHANGE THIS and the matching --auth value in platformio.ini.
#define OTA_PASSWORD "remed1234"
#define OTA_HOSTNAME "remed"
