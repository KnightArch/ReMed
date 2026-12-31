// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Buttons.h"
#include "config.h"

static const uint32_t DEBOUNCE_MS = 30, LONG_MS = 800, REPEAT_DELAY_MS = 500, REPEAT_MS = 120;

void Buttons::begin() {
  const uint8_t pins[4] = {PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_OK, PIN_BTN_BACK};
  const Btn se[4] = {Btn::UP, Btn::DOWN, Btn::ENTER, Btn::BACK};
  const Btn le[4] = {Btn::NONE, Btn::NONE, Btn::ENTER_LONG, Btn::BACK_LONG};
  for (int i = 0; i < 4; i++) {
    pinMode(pins[i], INPUT_PULLUP);
    b[i] = {pins[i], se[i], le[i], i < 2, false, false, false, 0, 0, 0};
  }
}

Btn Buttons::poll() {
  uint32_t now = millis();
  for (auto& x : b) {
    bool pressed = digitalRead(x.pin) == LOW;
    if (pressed != x.raw) { x.raw = pressed; x.tChange = now; }
    if (now - x.tChange >= DEBOUNCE_MS && pressed != x.stable) {
      x.stable = pressed;
      if (pressed) {
        x.tPress = now; x.longDone = false; x.tRep = now + REPEAT_DELAY_MS;
        if (x.repeat) push(x.shortEv);
      } else if (!x.repeat && !x.longDone) {
        push(x.shortEv);
      }
    }
    if (x.stable) {
      if (x.repeat) {
        if ((int32_t)(now - x.tRep) >= 0) { push(x.shortEv); x.tRep = now + REPEAT_MS; }
      } else if (x.longEv != Btn::NONE && !x.longDone && now - x.tPress >= LONG_MS) {
        x.longDone = true;
        push(x.longEv);
      }
    }
  }
  if (qh == qt) return Btn::NONE;
  Btn e = q[qh];
  qh = (qh + 1) & 7;
  return e;
}
