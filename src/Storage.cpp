// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Storage.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include "TimeZones.h"

static const char* F_MEDS = "/meds.json";
static const char* F_SET  = "/settings.json";
static const char* F_LOG  = "/log.csv";

bool Storage::begin(Health& h) {
  if (!LittleFS.begin(true)) {  // true = format on first use / corruption
    fsOk = false;
    h.set(HW_STORAGE, HwState::FAIL,
          "Falha ao montar a memoria interna (LittleFS). O aparelho funciona, mas medicamentos e "
          "configuracoes NAO serao salvos. Tente apagar a flash e regravar o firmware.");
    return false;
  }
  fsOk = true;
  loadSettings();
  if (loadMeds()) h.set(HW_STORAGE, HwState::GOOD, "Memoria OK. %u medicamento(s) carregado(s).", count);
  else h.set(HW_STORAGE, HwState::WARN,
             "Arquivo de medicamentos corrompido: guardado como meds.bad e a lista comecou vazia.");
  return true;
}

void Storage::loadSettings() {
  File f = LittleFS.open(F_SET, "r");
  if (!f) return;
  JsonDocument doc;
  if (deserializeJson(doc, f)) { f.close(); return; }
  f.close();
  cfg.tzMin = doc["tz"] | -180;
  cfg.sound = doc["snd"] | true;
  cfg.wifiOn = doc["wifi"] | true;
  cfg.rotation = (uint8_t)((doc["rot"] | (int)DISPLAY_ROTATION) & 3);
  strlcpy(cfg.tzId, doc["tzid"] | "", sizeof cfg.tzId);
  if (!doc["tzid"].is<const char*>()) {        // file from an older version: map the offset to a preset
    cfg.tzId[0] = 0;
    for (int r = 0; r < TZ_REGION_COUNT && !cfg.tzId[0]; r++)
      for (int z = 0; z < TZ_REGIONS[r].count; z++)
        if (TZ_REGIONS[r].zones[z].utcOffsetMin == cfg.tzMin) {
          strlcpy(cfg.tzId, TZ_REGIONS[r].zones[z].id, sizeof cfg.tzId);
          break;
        }
  }
  cfg.brightAuto = doc["ba"] | true;
  cfg.brightPct = (uint8_t)constrain((int)(doc["bp"] | 100), 10, 100);
  cfg.alertModerateMin = doc["am"] | (int)DEFAULT_MODERATE_MIN;
  cfg.alertSevereMin   = doc["as"] | (int)DEFAULT_SEVERE_MIN;
  cfg.alertMissedMin   = doc["ax"] | (int)DEFAULT_MISSED_MIN;
  cfg.snoozeMin        = doc["sn"] | (int)DEFAULT_SNOOZE_MIN;
  if (!(cfg.alertModerateMin > 0 && cfg.alertModerateMin < cfg.alertSevereMin &&
        cfg.alertSevereMin < cfg.alertMissedMin) || cfg.snoozeMin == 0) {
    cfg.alertModerateMin = DEFAULT_MODERATE_MIN;   // inconsistent file: back to safe defaults
    cfg.alertSevereMin = DEFAULT_SEVERE_MIN;
    cfg.alertMissedMin = DEFAULT_MISSED_MIN;
    cfg.snoozeMin = DEFAULT_SNOOZE_MIN;
  }
  strlcpy(cfg.ssid, doc["ssid"] | "", sizeof cfg.ssid);
  strlcpy(cfg.pass, doc["pass"] | "", sizeof cfg.pass);
}

bool Storage::saveSettings() {
  if (!fsOk) return false;
  JsonDocument doc;
  doc["tz"] = cfg.tzMin;
  doc["snd"] = cfg.sound;
  doc["wifi"] = cfg.wifiOn;
  doc["rot"] = cfg.rotation;
  doc["tzid"] = cfg.tzId;
  doc["ba"] = cfg.brightAuto;
  doc["bp"] = cfg.brightPct;
  doc["am"] = cfg.alertModerateMin;
  doc["as"] = cfg.alertSevereMin;
  doc["ax"] = cfg.alertMissedMin;
  doc["sn"] = cfg.snoozeMin;
  doc["ssid"] = cfg.ssid;
  doc["pass"] = cfg.pass;
  File f = LittleFS.open("/settings.tmp", "w");
  if (!f) return false;
  size_t n = serializeJson(doc, f);
  f.close();
  if (!n) return false;
  return LittleFS.rename("/settings.tmp", F_SET);
}

bool Storage::loadMeds() {
  count = 0;
  File f = LittleFS.open(F_MEDS, "r");
  if (!f) return true;  // first boot
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, f);
  f.close();
  if (e) {
    LittleFS.rename(F_MEDS, "/meds.bad");
    return false;
  }
  for (JsonObject o : doc.as<JsonArray>()) {
    if (count >= MAX_MEDS) break;
    Med& m = meds[count];
    memset(&m, 0, sizeof m);
    strlcpy(m.name, o["n"] | "", sizeof m.name);
    m.qty = o["q"] | 1;
    m.hour = o["h"] | 8;
    m.minute = o["m"] | 0;
    m.days = o["d"] | 0x7F;
    m.enabled = o["e"] | true;
    m.since = o["s"] | 0;
    m.handled = o["x"] | 0;
    m.lastTaken = o["l"] | 0;
    count++;
  }
  return true;
}

bool Storage::saveMeds() {
  if (!fsOk) return false;
  JsonDocument doc;
  JsonArray a = doc.to<JsonArray>();
  for (uint8_t i = 0; i < count; i++) {
    const Med& m = meds[i];
    JsonObject o = a.add<JsonObject>();
    o["n"] = m.name; o["q"] = m.qty; o["h"] = m.hour; o["m"] = m.minute; o["d"] = m.days;
    o["e"] = m.enabled; o["s"] = m.since; o["x"] = m.handled; o["l"] = m.lastTaken;
  }
  File f = LittleFS.open("/meds.tmp", "w");   // write to temp then rename: power loss safe
  if (!f) return false;
  size_t n = serializeJson(doc, f);
  f.close();
  if (!n) return false;
  return LittleFS.rename("/meds.tmp", F_MEDS);
}

int Storage::addMed(uint32_t nowUtc) {
  if (count >= MAX_MEDS) return -1;
  Med& m = meds[count];
  memset(&m, 0, sizeof m);
  strlcpy(m.name, "Remedio", sizeof m.name);
  m.qty = 1; m.hour = 8; m.minute = 0; m.days = 0x7F; m.enabled = true; m.since = nowUtc;
  int i = count++;
  saveMeds();
  return i;
}

void Storage::removeMed(uint8_t i) {
  if (i >= count) return;
  for (uint8_t k = i; k + 1 < count; k++) meds[k] = meds[k + 1];
  count--;
}

void Storage::sortByTime() {
  for (int i = 1; i < count; i++) {
    Med key = meds[i];
    int j = i - 1;
    while (j >= 0 && (meds[j].hour * 60 + meds[j].minute) > (key.hour * 60 + key.minute)) {
      meds[j + 1] = meds[j];
      j--;
    }
    meds[j + 1] = key;
  }
}

void Storage::logEvent(uint32_t t, char kind, const char* name) {
  if (!fsOk) return;
  File chk = LittleFS.open(F_LOG, "r");
  if (chk) {
    size_t sz = chk.size();
    chk.close();
    if (sz > 16384) { LittleFS.remove("/log.old"); LittleFS.rename(F_LOG, "/log.old"); }
  }
  File f = LittleFS.open(F_LOG, "a");
  if (f) { f.printf("%lu,%c,%s\n", (unsigned long)t, kind, name); f.close(); }
}

int Storage::recentLog(LogEntry* out, int maxN) {
  if (!fsOk || maxN <= 0 || maxN > 16) return 0;
  File f = LittleFS.open(F_LOG, "r");
  if (!f) return 0;
  LogEntry ring[16];
  int total = 0;
  while (f.available()) {
    String ln = f.readStringUntil('\n');
    int c1 = ln.indexOf(',');
    int c2 = ln.indexOf(',', c1 + 1);
    if (c1 < 0 || c2 < 0) continue;
    LogEntry e;
    e.t = strtoul(ln.c_str(), nullptr, 10);
    e.kind = ln[c1 + 1];
    strlcpy(e.name, ln.c_str() + c2 + 1, sizeof e.name);
    ring[total % maxN] = e;
    total++;
  }
  f.close();
  int n = total < maxN ? total : maxN;
  for (int i = 0; i < n; i++) out[i] = ring[(total - 1 - i) % maxN];
  return n;
}
