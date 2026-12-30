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

void Net::start() {
  Settings& cfg = st->cfg;
  if (!cfg.wifiOn) { active = false; hp->set(HW_WIFI, HwState::OFF, "Wi-Fi desligado nas configuracoes."); return; }
  if (!cfg.ssid[0]) {
    active = false;
    hp->set(HW_WIFI, HwState::OFF,
            "Nenhuma rede configurada. Pelo USB envie: wifi NOME_DA_REDE|SENHA "
            "(configuracao pelo proprio aparelho e pelo celular vem na proxima versao).");
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(OTA_HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(cfg.ssid, cfg.pass);
  active = true; wasConn = false; reported = false;
  attemptStart = millis();
  hp->set(HW_WIFI, HwState::UNKNOWN, "Conectando a '%s'...", cfg.ssid);
}

void Net::onConnected() {
  hp->set(HW_WIFI, HwState::GOOD, "Conectado a '%s', IP %s. Atualizacao sem fio (OTA): %s.local",
          st->cfg.ssid, WiFi.localIP().toString().c_str(), OTA_HOSTNAME);
  configTime(0, 0, "pool.ntp.org", "time.google.com", "a.st1.ntp.br");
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
}

void Net::loop() {
  if (g_ntp) { g_ntp = false; clk->ntpSynced(); }
  if (!active) return;
  if (WiFi.status() == WL_CONNECTED) {
    if (!wasConn) { wasConn = true; onConnected(); }
    if (otaStarted) ArduinoOTA.handle();
    return;
  }
  if (wasConn) {
    wasConn = false; reported = false; attemptStart = millis();
    hp->set(HW_WIFI, HwState::WARN, "Conexao Wi-Fi perdida. Tentando reconectar...");
  } else if (!reported && millis() - attemptStart > 20000) {
    reported = true;
    wl_status_t s = WiFi.status();
    if (s == WL_NO_SSID_AVAIL)
      hp->set(HW_WIFI, HwState::WARN, "Rede '%s' nao encontrada. Fora de alcance ou rede 5 GHz (o ESP32-S3 so usa 2.4 GHz).", st->cfg.ssid);
    else if (s == WL_CONNECT_FAILED)
      hp->set(HW_WIFI, HwState::WARN, "Falha ao conectar em '%s': senha incorreta?", st->cfg.ssid);
    else
      hp->set(HW_WIFI, HwState::WARN, "Nao conectou em '%s' apos 20 s (status %d). Continua tentando em segundo plano.", st->cfg.ssid, (int)s);
  }
}

bool Net::connected() const { return active && WiFi.status() == WL_CONNECTED; }
int Net::otaPercent() const { return g_otaPct; }
String Net::ip() const { return connected() ? WiFi.localIP().toString() : String("-"); }

const char* Net::statusText() const {
  if (!st->cfg.wifiOn) return "desligado";
  if (!st->cfg.ssid[0]) return "sem rede";
  return connected() ? "conectado" : "conectando...";
}

void Net::setEnabled(bool on) {
  st->cfg.wifiOn = on;
  st->saveSettings();
  if (on) { start(); return; }
  WiFi.disconnect(true, false);
  WiFi.mode(WIFI_OFF);
  active = false; wasConn = false;
  hp->set(HW_WIFI, HwState::OFF, "Wi-Fi desligado nas configuracoes.");
}

void Net::setCredentials(const char* ssid, const char* pass) {
  strlcpy(st->cfg.ssid, ssid, sizeof st->cfg.ssid);
  strlcpy(st->cfg.pass, pass, sizeof st->cfg.pass);
  st->cfg.wifiOn = true;
  st->saveSettings();
  WiFi.disconnect();
  start();
}
