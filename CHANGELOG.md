# ReMed changelog

## 0.1.5 - 2026-12-31
Added
- SPDX license headers (`AGPL-3.0-or-later`, copyright 2026 KnightArch) in every source file.
- Wi-Fi serial command now uses `wifi NAME:PASSWORD` (split at the first colon). Also `wifi ssid NAME` +
  `wifi pass PASSWORD` for names with a colon, and `wifi forget` / `wifi status`.
  A wrongly formatted command is rejected with a message; the password is never printed or shown.
- NTP check: *Configuracoes > Hora > Testar sincronia* (measures the deviation without changing the clock)
  and *Sincronizar agora* (sets the system clock and the RTC). Green up to 2 s, yellow up to 60 s, red above
  that or on any error (no Wi-Fi, DNS, timeout, invalid reply). Serial commands `ntp` and `ntp sync`.
- Settings menus: *Hora*, *Alertas* (moderate, severe, missed, snooze times), *Tela* (rotation, manual or
  automatic brightness), *Som*, *Wi-Fi*. Alert settings are saved in flash.
- Time zone presets (Brazil: Noronha, Brasilia, Manaus, Acre) plus manual offset. The table in
  `src/TimeZones.cpp` is ready for more zones: see `docs/ADDING_TIME_ZONES.md`.
- Documentation: `README.md` (replaces `README.txt`), `docs/WIRING.md`, `docs/ROADMAP.md`,
  `docs/ADDING_TIME_ZONES.md`. The missed-dose rule is documented in the README and on the device.

Changed
- `ALERT_*_AFTER_S` and `SNOOZE_S` were removed from `config.h`; they are now defaults (`DEFAULT_*_MIN`) for
  settings stored in flash. New `ALERT_UNIT_S` (60) lets bench tests use seconds instead of minutes.
- Settings menu reorganized into submenus. Settings saved by older versions are migrated automatically
  (the saved time zone offset is mapped to a preset).

Fixed
- A badly formatted Wi-Fi command saved the whole text, including the password, as the network name and
  showed it on screen.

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
