#pragma once
#include <Arduino.h>
#include "Storage.h"
#include "Clock.h"
#include "Health.h"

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
  const char* statusText() const;
  String ip() const;

 private:
  Storage* st = nullptr;
  Clock* clk = nullptr;
  Health* hp = nullptr;
  bool active = false, wasConn = false, reported = false, otaStarted = false;
  uint32_t attemptStart = 0;
  void start();
  void onConnected();
};
