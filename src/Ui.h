// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include "Buttons.h"
#include "hal/IDisplay.h"

class Screen {
 public:
  virtual ~Screen() {}
  virtual void onButton(Btn b) = 0;
  virtual void draw() = 0;
  virtual void tick() {}                       // ~10 Hz
  virtual void resume() {}                     // a screen above this one was closed
  virtual bool needsRedraw() { return false; } // polled every loop (clock, alert state...)
  virtual bool isAlert() const { return false; }
  virtual bool editing() const { return false; }  // true = do not auto-return to Home
};

// Screen stack + layout helpers. Layout is derived from the display size, so
// the same screens work on 240x240 color and 128x64 mono.
class Ui {
 public:
  IDisplay* d = nullptr;
  int sc = 1, cw = 6, chh = 8, lineH = 8, nCols = 21, nRows = 8;

  void begin(IDisplay* disp);
  void bootScreen();
  void loop();
  void handle(Btn b);

  // Navigation (deferred: safe to call from inside a screen's own callbacks)
  void push(Screen* s);
  void pop();
  void goHome();
  void applyRotation(uint8_t r);   // rotate now and re-layout (live preview)
  void invalidate(bool full = false) { dirty = true; if (full) fullClear = true; }

  // Drawing helpers
  int vis() const { return nRows - 2; }        // content rows between header and hint
  void row(int r, const char* s, Style st = Style::NORMAL, bool sel = false);
  void rowLR(int r, const char* l, const char* rr, Style st = Style::NORMAL, bool sel = false);
  void blank(int r0, int r1, Style st = Style::NORMAL);
  void header(const char* t) { row(0, t, Style::ACCENT, true); }
  void hint(const char* t, Style st = Style::DIM) { row(nRows - 1, t, st); }
  void wrap(int r0, int r1, const char* s, Style st = Style::NORMAL);

 private:
  struct Cmd { uint8_t type; Screen* s; };
  static const int MAXD = 8, MAXQ = 6;
  Screen* stack[MAXD];
  int depth = 0;
  Cmd q[MAXQ];
  int nq = 0;
  bool dirty = true, fullClear = true, wasOta = false;
  uint32_t lastTick = 0, lastActivity = 0, lastOta = 0;
  void layout();
  void enqueue(uint8_t type, Screen* s);
  void applyDeferred();
  void drawOta(int pct);
};
extern Ui ui;
