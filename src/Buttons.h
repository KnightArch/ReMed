// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Arduino.h>

// Events. Up/Down repeat while held; Enter/Back fire on release, or as *_LONG after 0.8 s.
enum class Btn : uint8_t { NONE, UP, DOWN, ENTER, BACK, ENTER_LONG, BACK_LONG };

class Buttons {
 public:
  void begin();
  Btn poll();   // call every loop; returns one event at a time

 private:
  struct B {
    uint8_t pin; Btn shortEv, longEv; bool repeat;
    bool raw, stable, longDone;
    uint32_t tChange, tPress, tRep;
  };
  B b[4];
  Btn q[8];
  uint8_t qh = 0, qt = 0;
  void push(Btn e) { uint8_t n = (qt + 1) & 7; if (n != qh) { q[qt] = e; qt = n; } }
};
