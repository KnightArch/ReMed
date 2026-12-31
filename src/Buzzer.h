// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <Arduino.h>

struct BeepStep { uint16_t freq; uint16_t ms; };   // freq 0 = pause

// Non-blocking pattern player for a passive buzzer driven through a transistor.
class Buzzer {
 public:
  void begin();
  void setEnabled(bool e) { enabled = e; if (!e) stop(); }
  void update();
  void stop();
  bool busy() const { return seq != nullptr; }

  void beepDue();
  void beepModerate();
  void beepSevere();
  void beepOk();
  void beepError();
  void click();
  void test();   // plays even when sound is disabled

 private:
  const BeepStep* seq = nullptr;
  uint8_t n = 0, idx = 0;
  uint32_t stepEnd = 0;
  bool enabled = true;
  bool attached = false;      // PWM currently drives the pin
  void idle();                // silent state: pin held at the module's "off" level
  void play(const BeepStep* s, uint8_t count, bool force = false);
  void startStep();
};
