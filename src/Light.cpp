// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Light.h"
#include "config.h"

void Light::begin(Health& h) {
  hp = &h;
  if (!Health::i2cPresent(I2C_ADDR_BH1750)) {
    h.set(HW_LIGHT, HwState::WARN,
          "BH1750 nao encontrado no I2C (0x23). Confira SDA=GPIO%d, SCL=GPIO%d, 3V3 e GND. "
          "Brilho do display fica fixo no maximo.", PIN_I2C_SDA, PIN_I2C_SCL);
    return;
  }
  if (!bh.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    h.set(HW_LIGHT, HwState::WARN, "BH1750 respondeu no I2C mas nao iniciou. Brilho fixo.");
    return;
  }
  ok = true;
  h.set(HW_LIGHT, HwState::GOOD, "BH1750 OK. Brilho automatico ativo.");
}

void Light::update() {
  if (!ok || millis() - last < 500) return;
  last = millis();
  float l = bh.readLightLevel();
  if (l < 0) {
    if (++fails >= 5) {
      ok = false;
      smooth = 255;
      hp->set(HW_LIGHT, HwState::WARN, "Sensor de luz parou de responder (cabo solto?). Brilho fixo no maximo.");
    }
    return;
  }
  fails = 0;
  lux = l;
  float target = 25.0f + (l > 200.0f ? 200.0f : l) * (230.0f / 200.0f);
  smooth = smooth * 0.7f + target * 0.3f;
}
