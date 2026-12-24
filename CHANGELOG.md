# ReMed changelog

## 0.1.4 - 2026-11-22
- Fixed the buzzer transistor overheating: new BUZZER_ACTIVE_LOW setting (config.h, default true)
  holds the signal HIGH while silent, and the pauses between beeps now switch the output off.
  Hardware: power the buzzer module from 3V3 (not 5V) so a 3.3V signal can turn a PNP module fully off.

## 0.1.3 - 2026-11-22
- New menu: Configuracoes > Tela > Rotacao (0/90/180/270 degrees, live preview, saved in flash).
  DISPLAY_ROTATION in config.h is now only the first-boot default. OLED offers 0/180 only.
- Fixed the screen going dark on every clock update: Home and Alert screens now overwrite text
  in place instead of clearing the whole screen (a clear only happens when the layout changes).

## 0.1.2 - 2026-11-22
- Wi-Fi states are now consistent everywhere (Wi-Fi screen, Diagnostico page, serial log):
  DESLIGADO (off), LIGADO (on, no saved network or still connecting),
  DESCONECTADO (network saved but connection failed/lost, with the likely cause), CONECTADO.
  The Wi-Fi screen and the Wi-Fi diagnostic page refresh live.
- New DISPLAY_ROTATION setting in config.h (0/90/180/270) for ST7789 and SSD1306.

## 0.1.1 - 2026-11-22
- Compiles on Arduino-ESP32 core 3.x and 2.x (new src/Pwm.h replaces ledcSetup/ledcAttachPin).
- partitions.csv for ESP32-S3 N16R8 (16 MB): 2 OTA slots of 3 MB + 2 MB LittleFS labelled "spiffs".
- README.txt updated with the Tools menu settings for the N16R8.
- No functional changes in the firmware logic.

## 0.1.0 - first skeleton
- Display abstraction (ST7789 / SSD1306 / none), tree menu, medicine registry, 3-level alerts,
  DS3231 + NTP time, hardware self-check (Health), OTA, serial console.
