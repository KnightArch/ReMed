// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// Shared implementation for every Adafruit_GFX based panel.
#include <Adafruit_GFX.h>
#include "IDisplay.h"

class GfxDisplay : public IDisplay {
 protected:
  Adafruit_GFX* g = nullptr;
  virtual uint16_t fg(Style s) const = 0;
  virtual uint16_t bg(Style s) const = 0;

 public:
  void setRotation(uint8_t r) override { if (g) g->setRotation(r & 3); }
  int width() const override { return g ? g->width() : 0; }
  int height() const override { return g ? g->height() : 0; }
  void clear(Style s) override { if (g) g->fillScreen(bg(s)); }
  void fillRect(int x, int y, int w, int h, Style s) override {
    if (g) g->fillRect(x, y, w, h, fg(s));
  }
  void text(int x, int y, const char* t, int size, Style st, bool selected) override {
    if (!g) return;
    uint16_t f = fg(st), b = bg(st);
    if (selected) { uint16_t tmp = f; f = b; b = tmp; }
    g->setTextSize(size);
    g->setTextWrap(false);
    g->setTextColor(f, b);
    g->setCursor(x, y);
    g->print(t);
  }
};
