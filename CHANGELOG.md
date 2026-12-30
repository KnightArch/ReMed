# ReMed changelog

## 0.1.1 - 2026-11-22
- Compiles on Arduino-ESP32 core 3.x and 2.x (new src/Pwm.h replaces ledcSetup/ledcAttachPin).
- partitions.csv for ESP32-S3 N16R8 (16 MB): 2 OTA slots of 3 MB + 2 MB LittleFS labelled "spiffs".
- README.txt updated with the Tools menu settings for the N16R8.
- No functional changes in the firmware logic.

## 0.1.0 - first skeleton
- Display abstraction (ST7789 / SSD1306 / none), tree menu, medicine registry, 3-level alerts,
  DS3231 + NTP time, hardware self-check (Health), OTA, serial console.
