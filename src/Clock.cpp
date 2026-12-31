// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Clock.h"
#include <sys/time.h>

static int32_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int32_t)doe - 719468;
}

void Clock::setSystem(uint32_t t) {
  timeval tv = {(time_t)t, 0};
  settimeofday(&tv, nullptr);
}

void Clock::begin(Health& h, int tz) {
  tzMin = tz;
  rtcOk = Health::i2cPresent(I2C_ADDR_RTC) && rtc.begin();
  if (!rtcOk) {
    h.set(HW_RTC, HwState::WARN,
          "DS3231 nao encontrado no I2C (0x68). Confira SDA=GPIO%d, SCL=GPIO%d, 3V3 e GND. "
          "Usando relogio interno: a hora se perde ao desligar (use Wi-Fi ou ajuste manual).",
          PIN_I2C_SDA, PIN_I2C_SCL);
    return;
  }
  if (rtc.lostPower()) {
    h.set(HW_RTC, HwState::WARN,
          "RTC encontrado, mas sem hora valida (primeiro uso ou bateria CR2032 fraca/ausente). "
          "Ajuste a hora no menu ou conecte ao Wi-Fi.");
    return;
  }
  uint32_t t = rtc.now().unixtime();
  if (t < MIN_VALID_EPOCH) {
    h.set(HW_RTC, HwState::WARN, "RTC com data invalida (%lu). Ajuste a hora no menu.", (unsigned long)t);
    return;
  }
  setSystem(t);
  src = TimeSource::RTC;
  h.set(HW_RTC, HwState::GOOD, "DS3231 OK. Hora carregada do RTC.");
}

void Clock::setUtc(uint32_t t, TimeSource s) {
  setSystem(t);
  src = s;
  lastSyncUtc = t;
  if (rtcOk) rtc.adjust(DateTime(t));
}

void Clock::setLocal(int y, int mo, int d, int h, int mi) {
  int64_t localEpoch = (int64_t)daysFromCivil(y, mo, d) * 86400 + h * 3600 + mi * 60;
  setUtc((uint32_t)(localEpoch - (int64_t)tzMin * 60), TimeSource::MANUAL);
}

void Clock::ntpSynced() {
  if (!valid()) return;
  src = TimeSource::NTP;
  lastSyncUtc = utc();
  if (rtcOk) rtc.adjust(DateTime((uint32_t)time(nullptr)));
  Serial.println("[Hora] Sincronizada por NTP e gravada no RTC");
}
