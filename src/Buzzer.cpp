// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Buzzer.h"
#include "config.h"
#include "Pwm.h"

static const BeepStep P_DUE[]   = {{BUZZER_BASE_HZ, 250}};
static const BeepStep P_MOD[]   = {{BUZZER_BASE_HZ, 200}, {0, 150}, {BUZZER_BASE_HZ, 200}};
static const BeepStep P_SEV[]   = {{3300, 120}, {0, 80}, {3300, 120}, {0, 80}, {3300, 120}, {0, 80}, {3300, 300}};
static const BeepStep P_OK[]    = {{2000, 80}, {0, 40}, {3000, 120}};
static const BeepStep P_ERR[]   = {{1000, 150}, {0, 100}, {1000, 150}, {0, 100}, {1000, 150}};
static const BeepStep P_CLICK[] = {{2400, 15}};

void Buzzer::idle() {
  if (attached) { pwmEnd(PIN_BUZZER); attached = false; }
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, BUZZER_ACTIVE_LOW ? HIGH : LOW);   // transistor OFF
}

void Buzzer::begin() {
  idle();
}

void Buzzer::startStep() {
  if (seq[idx].freq == 0) {            // pause: really switch the transistor off
    idle();
  } else {
    if (!attached) { pwmBegin(PIN_BUZZER, LEDC_CH_BUZZER, BUZZER_BASE_HZ, 8); attached = true; }
    pwmTone(PIN_BUZZER, LEDC_CH_BUZZER, seq[idx].freq);
  }
  stepEnd = millis() + seq[idx].ms;
}

void Buzzer::play(const BeepStep* s, uint8_t count, bool force) {
  if (!enabled && !force) return;
  seq = s; n = count; idx = 0;
  startStep();
}

void Buzzer::stop() {
  seq = nullptr;
  idle();
}

void Buzzer::update() {
  if (!seq) return;
  if ((int32_t)(millis() - stepEnd) < 0) return;
  if (++idx >= n) { stop(); return; }
  startStep();
}

#define COUNT(a) ((uint8_t)(sizeof(a) / sizeof(a[0])))
void Buzzer::beepDue()      { play(P_DUE, COUNT(P_DUE)); }
void Buzzer::beepModerate() { play(P_MOD, COUNT(P_MOD)); }
void Buzzer::beepSevere()   { play(P_SEV, COUNT(P_SEV)); }
void Buzzer::beepOk()       { play(P_OK, COUNT(P_OK)); }
void Buzzer::beepError()    { play(P_ERR, COUNT(P_ERR), true); }
void Buzzer::click()        { if (!busy()) play(P_CLICK, COUNT(P_CLICK)); }
void Buzzer::test()         { play(P_MOD, COUNT(P_MOD), true); }
