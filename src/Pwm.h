// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// PWM/tone helpers that compile on Arduino-ESP32 core 2.x (channel based API)
// and core 3.x (pin based API). Channels are explicit so the buzzer and the
// backlight never share a LEDC timer (channels 0/1 share one, 2/3 the next).
#include <Arduino.h>
#if __has_include(<esp_arduino_version.h>)
#include <esp_arduino_version.h>
#endif

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
#define REMED_CORE3 1
#else
#define REMED_CORE3 0
#endif

inline void pwmBegin(int pin, int ch, uint32_t freq, uint8_t bits) {
#if REMED_CORE3
  ledcAttachChannel(pin, freq, bits, ch);
#else
  ledcSetup(ch, freq, bits);
  ledcAttachPin(pin, ch);
#endif
}
inline void pwmDuty(int pin, int ch, uint32_t duty) {
#if REMED_CORE3
  (void)ch; ledcWrite(pin, duty);
#else
  (void)pin; ledcWrite(ch, duty);
#endif
}
inline void pwmTone(int pin, int ch, uint32_t freq) {   // freq 0 = silence
#if REMED_CORE3
  (void)ch; ledcWriteTone(pin, freq);
#else
  (void)pin; ledcWriteTone(ch, freq);
#endif
}
inline void pwmEnd(int pin) {   // release the pin from PWM so it can be driven as plain GPIO
#if REMED_CORE3
  ledcDetach(pin);
#else
  ledcDetachPin(pin);
#endif
}
