// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Health.h"
#include <Wire.h>
#include <stdarg.h>

static const char* LABELS[HW_COUNT] = {"Display", "Relogio RTC", "Sensor de luz", "Memoria", "Buzzer", "Wi-Fi"};

static const char* tag(HwState s) {
  switch (s) {
    case HwState::GOOD: return "OK   ";
    case HwState::WARN: return "AVISO";
    case HwState::FAIL: return "FALHA";
    case HwState::OFF:  return "OFF  ";
    default:            return "?    ";
  }
}

Health::Health() {
  for (int i = 0; i < HW_COUNT; i++) {
    items[i].label = LABELS[i];
    items[i].state = HwState::UNKNOWN;
    items[i].msg[0] = 0;
  }
}

void Health::set(HwId id, HwState st, const char* fmt, ...) {
  HwItem& it = items[id];
  it.state = st;
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(it.msg, sizeof it.msg, fmt, ap);
  va_end(ap);
  Serial.printf("[%s] %s: %s\n", tag(st), it.label, it.msg);
}

bool Health::anyProblem() const {
  for (int i = 0; i < HW_COUNT; i++)
    if (items[i].state == HwState::WARN || items[i].state == HwState::FAIL) return true;
  return false;
}

bool Health::i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

void Health::scanI2C(Print& p) {
  p.print("Dispositivos I2C:");
  int n = 0;
  for (uint8_t a = 1; a < 127; a++) {
    if (i2cPresent(a)) { p.printf(" 0x%02X", a); n++; }
  }
  p.println(n ? "" : " nenhum (confira SDA/SCL, alimentacao 3V3 e GND)");
}

void Health::printReport(Print& p) const {
  p.println("\n=== Diagnostico ReMed ===");
  for (int i = 0; i < HW_COUNT; i++)
    p.printf("[%s] %s: %s\n", tag(items[i].state), items[i].label, items[i].msg);
  scanI2C(p);
  p.printf("Memoria livre: %u bytes\n", (unsigned)ESP.getFreeHeap());
  p.println("=========================");
}
