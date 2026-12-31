// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Arduino.h>

// The UI never uses raw colors: it asks for a semantic Style and each driver
// maps it (RGB565 on color panels, black/white inversion on mono panels).
enum class Style : uint8_t { NORMAL, DIM, ACCENT, GOOD, WARN, ALERT };

// Minimal display contract. Any new panel (OLED, TFT, e-ink via GxEPD2...)
// only has to implement this. Text uses the classic 6x8 GFX font scaled by `size`.
class IDisplay {
 public:
  virtual ~IDisplay() {}
  virtual bool begin() = 0;                 // false = panel not usable
  virtual const char* name() const = 0;
  virtual int width() const = 0;
  virtual int height() const = 0;
  virtual bool isColor() const = 0;
  virtual void clear(Style bg) = 0;         // fills with the style's background
  virtual void fillRect(int x, int y, int w, int h, Style s) = 0;  // fills with the style's foreground
  // Opaque text (draws its own background), so it can overwrite old text without a full clear.
  virtual void text(int x, int y, const char* s, int size, Style st, bool selected = false) = 0;
  virtual void present() {}                 // flush buffer (OLED, e-ink); no-op on TFT
  virtual void setBrightness(uint8_t v) { (void)v; }
  virtual void setRotation(uint8_t r) { (void)r; }   // 0..3 = 0/90/180/270 degrees
};
