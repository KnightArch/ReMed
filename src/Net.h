#pragma once
#include <Arduino.h>
#include "Storage.h"
#include "Clock.h"
#include "Health.h"

// User-facing Wi-Fi states, used identically by every screen and by the serial log:
//   OFF          setting is off
//   ON           setting is on, but not connected (no saved network yet, or still trying)
//   DISCONNECTED setting is on, a network is saved, but the connection failed or was lost
//   CONNECTED    associated with the network
enum class WifiState : uint8_t { OFF, ON, DISCONNECTED, CONNECTED };

// Wi-Fi station + NTP + ArduinoOTA. Fully optional: if there is no network the
// rest of the firmware does not care.
class Net {
 public:
  void begin(Storage* s, Clock* c, Health* h);
  void loop();
  bool connected() const;
  int otaPercent() const;                 // -1 when no OTA in progress
  void setEnabled(bool on);
  void setCredentials(const char* ssid, const char* pass);
  WifiState state() const;
  const char* stateText() const;                 // "DESLIGADO" / "LIGADO" / "DESCONECTADO" / "CONECTADO"
  void describe(char* out, size_t n) const;      // what is happening / what to check
  String ip() const;

 private:
  Storage* st = nullptr;
  Clock* clk = nullptr;
  Health* hp = nullptr;
  bool active = false, wasConn = false, failed = false, otaStarted = false;
  uint32_t attemptStart = 0;
  void start();
  void onConnected();
  void report();                                 // push current state to Health / serial
};
