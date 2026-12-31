// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Net.h"
#include <WiFi.h>
#include <ArduinoOTA.h>
#include "esp_sntp.h"
#include "config.h"

static volatile int g_otaPct = -1;
static volatile bool g_ntp = false;
static void ntpCb(struct timeval*) { g_ntp = true; }   // runs in the TCP/IP task: only set a flag

void Net::begin(Storage* s, Clock* c, Health* h) {
  st = s; clk = c; hp = h;
  WiFi.persistent(false);
  WiFi.mode(WIFI_OFF);
  sntp_set_time_sync_notification_cb(ntpCb);
  start();
}

WifiState Net::state() const {
  if (!st->cfg.wifiOn) return WifiState::OFF;
  if (connected()) return WifiState::CONNECTED;
  if (!st->cfg.ssid[0]) return WifiState::ON;          // on, but nothing to connect to
  return failed ? WifiState::DISCONNECTED : WifiState::ON;   // ON = still trying
}

const char* Net::stateText() const {
  switch (state()) {
    case WifiState::OFF: return "DESLIGADO";
    case WifiState::ON: return "LIGADO";
    case WifiState::DISCONNECTED: return "DESCONECTADO";
    default: return "CONECTADO";
  }
}

void Net::describe(char* o, size_t n) const {
  const Settings& c = st->cfg;
  switch (state()) {
    case WifiState::OFF:
      snprintf(o, n, "Wi-Fi desligado. Ligue em Configuracoes > Wi-Fi.");
      break;
    case WifiState::ON:
      if (!c.ssid[0])
        snprintf(o, n, "Ligado, mas nenhuma rede salva. Pelo USB envie: wifi NOME_DA_REDE|SENHA "
                       "(configuracao pelo proprio aparelho vem na proxima versao).");
      else
        snprintf(o, n, "Ligado. Conectando a '%s'...", c.ssid);
      break;
    case WifiState::DISCONNECTED: {
      wl_status_t s = WiFi.status();
      if (s == WL_NO_SSID_AVAIL)
        snprintf(o, n, "Rede '%s' nao encontrada. Fora de alcance ou rede 5 GHz (o ESP32-S3 so usa 2.4 GHz).", c.ssid);
      else if (s == WL_CONNECT_FAILED)
        snprintf(o, n, "Falha ao conectar em '%s': senha incorreta?", c.ssid);
      else
        snprintf(o, n, "Desconectado de '%s' (status %d). Tentando reconectar em segundo plano.", c.ssid, (int)s);
      break;
    }
    default:
      snprintf(o, n, "Conectado a '%s', IP %s. Atualizacao sem fio (OTA): %s.local",
               c.ssid, WiFi.localIP().toString().c_str(), OTA_HOSTNAME);
      break;
  }
}

void Net::report() {
  char buf[200];
  describe(buf, sizeof buf);
  HwState hs = HwState::UNKNOWN;
  switch (state()) {
    case WifiState::OFF: hs = HwState::OFF; break;
    case WifiState::ON: hs = HwState::UNKNOWN; break;
    case WifiState::DISCONNECTED: hs = HwState::WARN; break;
    default: hs = HwState::GOOD; break;
  }
  hp->set(HW_WIFI, hs, "%s: %s", stateText(), buf);
}

void Net::start() {
  Settings& cfg = st->cfg;
  failed = false; wasConn = false;
  if (!cfg.wifiOn || !cfg.ssid[0]) { active = false; report(); return; }
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(OTA_HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(cfg.ssid, cfg.pass);
  active = true;
  attemptStart = millis();
  report();
}

void Net::onConnected() {
  failed = false;
  configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);
  if (!otaStarted) {
    ArduinoOTA.setHostname(OTA_HOSTNAME);
    ArduinoOTA.setPassword(OTA_PASSWORD);
    ArduinoOTA.onStart([]() { g_otaPct = 0; });
    ArduinoOTA.onProgress([](unsigned p, unsigned t) { g_otaPct = t ? (int)((uint64_t)p * 100 / t) : 0; });
    ArduinoOTA.onEnd([]() { g_otaPct = 100; });
    ArduinoOTA.onError([](ota_error_t e) { g_otaPct = -1; Serial.printf("[OTA] erro %u\n", (unsigned)e); });
    ArduinoOTA.begin();
    otaStarted = true;
  }
  report();
}

void Net::loop() {
  if (g_ntp) { g_ntp = false; clk->ntpSynced(); }
  if (!active) return;
  if (WiFi.status() == WL_CONNECTED) {
    if (!wasConn) { wasConn = true; onConnected(); }
    if (otaStarted) ArduinoOTA.handle();
    return;
  }
  if (wasConn) {                       // connection lost
    wasConn = false; failed = true; attemptStart = millis();
    report();
  } else if (!failed && millis() - attemptStart > 20000) {   // never connected within 20 s
    failed = true;
    report();
  }
}

bool Net::connected() const { return active && WiFi.status() == WL_CONNECTED; }
int Net::otaPercent() const { return g_otaPct; }
String Net::ip() const { return connected() ? WiFi.localIP().toString() : String("-"); }

void Net::setEnabled(bool on) {
  st->cfg.wifiOn = on;
  st->saveSettings();
  if (on) { start(); return; }
  WiFi.disconnect(true, false);
  WiFi.mode(WIFI_OFF);
  active = false; wasConn = false; failed = false;
  report();
}

void Net::setCredentials(const char* ssid, const char* pass) {
  strlcpy(st->cfg.ssid, ssid, sizeof st->cfg.ssid);
  strlcpy(st->cfg.pass, pass, sizeof st->cfg.pass);
  st->cfg.wifiOn = true;
  st->saveSettings();
  WiFi.disconnect();
  start();
}

void Net::forget() {
  st->cfg.ssid[0] = 0;
  st->cfg.pass[0] = 0;
  st->saveSettings();
  WiFi.disconnect(true, false);
  WiFi.mode(WIFI_OFF);
  active = false; wasConn = false; failed = false;
  report();
}
