// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
// ReMed - medicine reminder (Arduino IDE 2.x sketch). See README.md for IDE settings.
#include <Arduino.h>
#include <Wire.h>
#include "src/App.h"
#include "src/Ui.h"
#include "src/hal/DisplayST7789.h"
#include "src/hal/DisplaySSD1306.h"
#include "src/hal/DisplayNull.h"

App app;

static IDisplay* createDisplay(Health& h) {
  IDisplay* d = nullptr;
#if DISPLAY_DRIVER == DISPLAY_ST7789
  d = new DisplayST7789();
#elif DISPLAY_DRIVER == DISPLAY_SSD1306
  d = new DisplaySSD1306();
#else
  if (Health::i2cPresent(I2C_ADDR_OLED)) d = new DisplaySSD1306();
  else d = new DisplayST7789();
#endif
  if (d->begin()) {
    if (d->isColor())
      h.set(HW_DISPLAY, HwState::GOOD,
            "%s iniciado (SPI nao permite detectar se esta ligado; se a tela ficar apagada confira "
            "SCK=%d MOSI=%d DC=%d RST=%d BL=%d, 3V3 e GND).",
            d->name(), PIN_TFT_SCK, PIN_TFT_MOSI, PIN_TFT_DC, PIN_TFT_RST, PIN_TFT_BL);
    else
      h.set(HW_DISPLAY, HwState::GOOD, "%s detectado no I2C (0x%02X).", d->name(), I2C_ADDR_OLED);
    return d;
  }
  delete d;
  h.set(HW_DISPLAY, HwState::FAIL,
        "Display nao respondeu (OLED esperado no I2C 0x%02X). O aparelho segue funcionando SEM tela: "
        "alarmes sonoros e comandos pelo USB continuam ativos.", I2C_ADDR_OLED);
  return new DisplayNull();
}

// ---- USB serial console (115200, line ending "Newline"): Wi-Fi setup and troubleshooting ----
// The password is never printed by the firmware. (The Serial Monitor shows what YOU type.)
static String lineBuf;
static String pendingSsid;   // used by "wifi ssid NAME" followed by "wifi pass PASSWORD"

static void saveWifi(const String& ssid, const String& pass) {
  if (ssid.length() < 1 || ssid.length() > 32) {
    Serial.println("Nome da rede invalido (use de 1 a 32 caracteres).");
    return;
  }
  if (pass.length() != 0 && (pass.length() < 8 || pass.length() > 63)) {
    Serial.printf("Senha invalida: tem %u caracteres, mas redes WPA exigem de 8 a 63 (ou vazia para rede aberta).\n",
                  (unsigned)pass.length());
    return;
  }
  app.net.setCredentials(ssid.c_str(), pass.c_str());
  Serial.printf("Rede '%s' salva (%s). Conectando...\n", ssid.c_str(), pass.length() ? "com senha" : "rede aberta");
}

static void cmdWifi(String a) {
  a.trim();
  if (a == "on") { app.net.setEnabled(true); return; }
  if (a == "off") { app.net.setEnabled(false); return; }
  if (a == "forget") { app.net.forget(); Serial.println("Rede esquecida."); return; }
  if (a.length() == 0 || a == "status") {
    Serial.printf("Wi-Fi: %s | rede: %s | IP: %s\n", app.net.stateText(),
                  app.store.cfg.ssid[0] ? app.store.cfg.ssid : "(nenhuma)", app.net.ip().c_str());
    return;
  }
  if (a.startsWith("ssid ")) {                    // for names that contain ':'
    pendingSsid = a.substring(5);
    pendingSsid.trim();
    if (!pendingSsid.length()) { Serial.println("Informe o nome: wifi ssid NOME"); return; }
    Serial.println("Nome guardado. Agora envie: wifi pass SENHA   (ou so 'wifi pass' para rede aberta)");
    return;
  }
  if (a == "pass" || a.startsWith("pass ")) {
    if (!pendingSsid.length()) { Serial.println("Envie antes o nome: wifi ssid NOME"); return; }
    saveWifi(pendingSsid, a.length() > 4 ? a.substring(5) : String(""));
    pendingSsid = "";
    return;
  }
  int c = a.indexOf(':');                          // wifi NAME:PASSWORD (split at the FIRST colon)
  if (c < 1) {
    if (a.indexOf('|') >= 0) Serial.println("O formato mudou: use ':' no lugar de '|'  ->  wifi NOME:SENHA");
    else Serial.println("Formato: wifi NOME:SENHA   (rede aberta: wifi NOME:)   ou veja 'help'");
    return;
  }
  saveWifi(a.substring(0, c), a.substring(c + 1));
}

static void handleLine(String s) {
  s.trim();
  if (!s.length()) return;
  if (s == "help") {
    Serial.println("Comandos:");
    Serial.println("  wifi NOME:SENHA        salva a rede (rede aberta: wifi NOME:)");
    Serial.println("  wifi ssid NOME  +  wifi pass SENHA   (para nomes com ':')");
    Serial.println("  wifi on | off | forget | status");
    Serial.println("  ntp                    testa a hora com servidores NTP");
    Serial.println("  ntp sync               testa e ajusta a hora (relogio e RTC)");
    Serial.println("  time | settime AAAA-MM-DD HH:MM | diag | reboot");
  } else if (s == "diag") {
    app.health.printReport(Serial);
  } else if (s == "time") {
    tm t;
    Clock::breakDown(app.clock.local(), t);
    Serial.printf("Hora local: %04d-%02d-%02d %02d:%02d:%02d (valida=%d, fuso=%d min, fonte=%s)\n",
                  t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec,
                  app.clock.valid(), app.clock.tzMin, app.clock.sourceName());
  } else if (s.startsWith("settime ")) {
    int y, mo, d, h, mi;
    if (sscanf(s.c_str() + 8, "%d-%d-%d %d:%d", &y, &mo, &d, &h, &mi) == 5) {
      app.clock.setLocal(y, mo, d, h, mi);
      Serial.println("Hora ajustada.");
    } else Serial.println("Formato: settime AAAA-MM-DD HH:MM");
  } else if (s == "ntp" || s == "ntp sync") {
    app.ntp.start(s == "ntp sync");
    Serial.println("Consultando servidores NTP... (o resultado aparece em instantes)");
  } else if (s == "wifi" || s.startsWith("wifi ")) {
    cmdWifi(s.length() > 4 ? s.substring(5) : String(""));
  } else if (s == "reboot") {
    ESP.restart();
  } else {
    Serial.println("Comando desconhecido. Digite help.");
  }
}

static void pollSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') { handleLine(lineBuf); lineBuf = ""; }
    else if (lineBuf.length() < 160) lineBuf += c;
  }
}

void setup() {
  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 1500) delay(10);   // native USB: give the monitor time to attach
  Serial.printf("\nReMed v%s\n", REMED_VERSION);

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  Wire.setTimeOut(50);   // a stuck I2C device must never hang the firmware

  app.store.begin(app.health);                       // settings first (time zone, sound, Wi-Fi)
  app.clock.begin(app.health, app.store.cfg.tzMin);
  app.buzzer.begin();
  app.buzzer.setEnabled(app.store.cfg.sound);
  app.health.set(HW_BUZZER, HwState::UNKNOWN,
                 "Sem leitura eletrica: confirme em Menu > Configuracoes > Testar som (GPIO%d, via transistor).",
                 PIN_BUZZER);
  app.light.begin(app.health);
  app.buttons.begin();
  app.disp = createDisplay(app.health);
  app.disp->setRotation(app.store.cfg.rotation);
  if (app.health.get(HW_DISPLAY).state == HwState::FAIL) app.buzzer.beepError();
  app.alerts.begin(&app.store, &app.clock, &app.buzzer);
  app.net.begin(&app.store, &app.clock, &app.health);
  app.ntp.begin(&app.clock, &app.net);

  ui.begin(app.disp);
  ui.bootScreen();
  app.health.printReport(Serial);
  delay(1800);
  ui.invalidate(true);
}

void loop() {
  Btn b = app.buttons.poll();
  if (b != Btn::NONE) ui.handle(b);

  app.buzzer.update();
  app.alerts.update();
  app.light.update();
  app.net.loop();
  app.ntp.poll();
  ui.loop();
  pollSerial();

  // Brightness: full during moderate/severe alerts, otherwise automatic (light sensor) or manual
  static uint32_t lastBr = 0;
  static int curBr = -100;
  if (millis() - lastBr > 500) {
    lastBr = millis();
    int br;
    if (app.alerts.level() >= Level::MODERATE) br = 255;
    else if (app.store.cfg.brightAuto) br = app.light.brightness();
    else br = (int)app.store.cfg.brightPct * 255 / 100;
    if (abs(br - curBr) >= 6) { app.disp->setBrightness((uint8_t)br); curBr = br; }
  }
  delay(2);
}
