// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "NtpCheck.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <sys/time.h>

static const char* const SERVERS[] = {NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3};
static const int N_SERVERS = sizeof(SERVERS) / sizeof(SERVERS[0]);
static const int64_t NTP_UNIX_DELTA = 2208988800LL;   // seconds between 1900 and 1970

static int64_t nowMs() {
  timeval tv;
  gettimeofday(&tv, nullptr);
  return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

static void putNtp(uint8_t* p, int64_t ms) {
  uint32_t s = (uint32_t)(ms / 1000 + NTP_UNIX_DELTA);
  uint32_t f = (uint32_t)(((uint64_t)(ms % 1000) << 32) / 1000);
  p[0] = s >> 24; p[1] = s >> 16; p[2] = s >> 8; p[3] = s;
  p[4] = f >> 24; p[5] = f >> 16; p[6] = f >> 8; p[7] = f;
}

static int64_t getNtp(const uint8_t* p) {   // unix milliseconds, INT64_MIN if the field is empty
  uint32_t s = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
  uint32_t f = ((uint32_t)p[4] << 24) | ((uint32_t)p[5] << 16) | ((uint32_t)p[6] << 8) | p[7];
  if (s == 0 && f == 0) return INT64_MIN;
  return ((int64_t)s - NTP_UNIX_DELTA) * 1000 + (int64_t)(((uint64_t)f * 1000) >> 32);
}

// One request/response exchange with a single server.
static NtpError query(const IPAddress& ip, NtpResult& r) {
  WiFiUDP udp;
  if (!udp.begin(12390)) return NtpError::INTERNAL;
  uint8_t req[48] = {0};
  req[0] = 0x23;                       // leap 0, version 4, mode 3 (client)
  int64_t t1 = nowMs();
  putNtp(req + 40, t1);                // our transmit time: the server echoes it back
  udp.beginPacket(ip, 123);
  udp.write(req, 48);
  if (!udp.endPacket()) { udp.stop(); return NtpError::TIMEOUT; }

  uint32_t start = millis();
  uint8_t rsp[48];
  while (millis() - start < NTP_TIMEOUT_MS) {
    int n = udp.parsePacket();
    if (n >= 48) {
      udp.read(rsp, 48);
      int64_t t4 = nowMs();
      udp.stop();
      uint8_t li = rsp[0] >> 6, mode = rsp[0] & 7, stratum = rsp[1];
      if (mode != 4 || li == 3 || stratum == 0 || stratum > 15) return NtpError::BAD_REPLY;
      if (memcmp(rsp + 24, req + 40, 8) != 0) return NtpError::BAD_REPLY;   // not our answer
      int64_t t2 = getNtp(rsp + 32), t3 = getNtp(rsp + 40);
      if (t2 == INT64_MIN || t3 == INT64_MIN) return NtpError::BAD_REPLY;
      if (t3 / 1000 < (int64_t)MIN_VALID_EPOCH) return NtpError::BAD_TIME;
      r.offsetMs = ((t2 - t1) + (t3 - t4)) / 2;
      int64_t rtt = (t4 - t1) - (t3 - t2);
      r.rttMs = rtt < 0 ? 0 : rtt > 100000 ? 100000 : (int32_t)rtt;
      return NtpError::NONE;
    }
    if (n > 0) udp.flush();            // wrong size: discard
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  udp.stop();
  return NtpError::TIMEOUT;
}

int NtpCheck::serverCount() { return N_SERVERS; }

const char* NtpCheck::errorText(NtpError e) {
  switch (e) {
    case NtpError::NO_WIFI:   return "Sem conexao Wi-Fi. Conecte a uma rede em Configuracoes > Wi-Fi e tente de novo.";
    case NtpError::DNS:       return "Nao foi possivel achar os servidores de hora (DNS). A rede pode estar sem internet.";
    case NtpError::TIMEOUT:   return "Os servidores NTP nao responderam. Rede sem internet ou porta UDP 123 bloqueada.";
    case NtpError::BAD_REPLY: return "Resposta invalida do servidor NTP (nao sincronizado ou corrompida). Tente de novo.";
    case NtpError::BAD_TIME:  return "O servidor devolveu uma data invalida. Tente de novo.";
    case NtpError::INTERNAL:  return "Erro interno (memoria). Reinicie o aparelho.";
    default:                  return "";
  }
}

bool NtpCheck::start(bool apply) {
  if (st == NtpStatus::RUNNING) {
    if (apply) applyWhenDone = true;   // a test is already running: upgrade it to a sync
    return false;
  }
  res = NtpResult();
  handled = false;
  applyWhenDone = apply;
  srvIdx = 0;
  st = NtpStatus::RUNNING;
  if (xTaskCreate(taskEntry, "ntpchk", 6144, this, 1, nullptr) != pdPASS) {
    res.err = NtpError::INTERNAL;
    st = NtpStatus::DONE;
  }
  return true;
}

void NtpCheck::taskEntry(void* self) {
  static_cast<NtpCheck*>(self)->run();
  vTaskDelete(nullptr);
}

void NtpCheck::finish(const NtpResult& r) {
  res = r;
  __sync_synchronize();
  st = NtpStatus::DONE;
}

void NtpCheck::run() {
  NtpResult r;
  if (!net->connected()) { r.err = NtpError::NO_WIFI; finish(r); return; }
  NtpError last = NtpError::DNS;
  for (int i = 0; i < N_SERVERS; i++) {
    srvIdx = i + 1;
    strlcpy(r.server, SERVERS[i], sizeof r.server);
    IPAddress ip;
    if (!WiFi.hostByName(SERVERS[i], ip)) { last = NtpError::DNS; continue; }
    NtpError e = query(ip, r);
    if (e == NtpError::NONE) { r.ok = true; r.err = NtpError::NONE; finish(r); return; }
    last = e;
  }
  r.ok = false;
  r.err = last;
  finish(r);
}

void NtpCheck::poll() {
  if (st != NtpStatus::DONE || handled) return;
  handled = true;
  if (!res.ok) {
    Serial.printf("[NTP] falha: %s\n", errorText(res.err));
    return;
  }
  if (applyWhenDone) {
    int64_t newMs = nowMs() + res.offsetMs;
    clk->setUtc((uint32_t)((newMs + 500) / 1000), TimeSource::NTP);   // system clock + RTC
    res.applied = true;
  }
  Serial.printf("[NTP] %s desvio %+.3f s, atraso de rede %d ms%s\n", res.server,
                (double)res.offsetMs / 1000.0, (int)res.rttMs,
                res.applied ? " -> hora ajustada" : "");
}

NtpGrade NtpCheck::grade() const {
  if (st != NtpStatus::DONE) return NtpGrade::NONE;
  if (!res.ok) return NtpGrade::BAD;
  if (res.applied) return NtpGrade::GOOD;
  int64_t a = res.offsetMs < 0 ? -res.offsetMs : res.offsetMs;
  if (a <= NTP_OK_TOLERANCE_MS) return NtpGrade::GOOD;
  if (a <= (int64_t)NTP_WARN_TOLERANCE_S * 1000) return NtpGrade::WARN;
  return NtpGrade::BAD;
}
