<!-- SPDX-FileCopyrightText: 2026 KnightArch -->
<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->

# ReMed

A stand-alone medicine reminder for the ESP32-S3: it keeps your medicine list and schedule, alerts you with a screen and a buzzer (three escalating levels), records what you took, and keeps the time with a battery-backed RTC, Wi-Fi/NTP and OTA updates.

> **Not a medical device.** ReMed is a hobby project. Do not rely on it as the only safeguard for anyone's medication.

**Status:** v0.1.5 prototype. See [CHANGELOG.md](CHANGELOG.md) and [docs/ROADMAP.md](docs/ROADMAP.md).

## Features

- Up to 10 medicines (`MAX_MEDS`, can be raised to 100), each with a name, a time, a quantity per intake and the weekdays it repeats.
- Three alert levels (due, moderate, severe) with different sounds and screen colors, snooze, and a history of taken and missed doses.
- Timekeeping: DS3231 RTC, NTP over Wi-Fi, or manual. Time zone presets and a built-in NTP test.
- Display abstraction: ST7789 IPS (main), SSD1306 OLED, or no display. Screen rotation and brightness (automatic or manual) in the menu.
- Hardware self-check: a missing part is reported with a hint on what to check, and the firmware keeps running.
- Wi-Fi setup over USB serial, wireless updates (OTA).

## Hardware

| Part | Notes |
|---|---|
| ESP32-S3-DevKitC-1 (N16R8) | 16 MB flash, 8 MB PSRAM |
| 1.3" IPS 240x240 ST7789 (SPI) | main display (0.96" SSD1306 OLED also supported) |
| DS3231 RTC module with battery | see the battery warning in [docs/WIRING.md](docs/WIRING.md) |
| BH1750 light sensor | automatic brightness |
| Passive buzzer module (PNP, "2TY"/S8550) | powered from 3V3 |
| 4 push buttons | 2 black (up/down), 1 green (OK), 1 red (back) |

Wiring: **[docs/WIRING.md](docs/WIRING.md)**.

## Build and upload (Arduino IDE 2.x)

1. **Boards Manager:** *esp32 by Espressif Systems*, version 2.0.17 or 3.x (both are supported).
2. **Library Manager:** Adafruit GFX Library, Adafruit ST7735 and ST7789 Library, Adafruit SSD1306, RTClib (Adafruit), BH1750 (Christopher Laws), ArduinoJson 7.x (accept the dependencies).
3. **Tools menu:**

   | Setting | Value |
   |---|---|
   | Board | ESP32S3 Dev Module |
   | USB CDC On Boot | **Disabled** with the TTL/UART port, **Enabled** with the OTG/USB port |
   | CPU Frequency | 240MHz (WiFi) |
   | Flash Mode / Flash Size | QIO 80MHz / 16MB (128Mb) |
   | Partition Scheme | any 16 MB scheme: `partitions.csv` in the sketch folder overrides it |
   | PSRAM | OPI PSRAM (never QSPI on this board) |
   | Upload Mode / Speed | UART0 / Hardware CDC, 921600 (460800 if uploads fail) |
   | USB Mode | Hardware CDC and JTAG |
   | Erase All Flash Before Sketch Upload | Disabled (enabling it erases your medicines) |

4. Open `ReMed.ino`, upload, then open the Serial Monitor (115200 baud, line ending **Newline**).

If the board is not detected: hold **BOOT**, tap **RESET**, release **BOOT**, then upload.

## First boot and controls

On first boot the device asks for the date and time (it starts from the firmware build time). Buttons: **black** = up/down (hold to repeat), **green** = OK, **red** = back. After 60 s without a key press the display returns to the home screen.

Menu tree (maximum depth 4):

```
Home
└ Menu
   ├ Medicamentos  → list → medicine → Nome / Hora / Quantidade / Dias / Ativo / Apagar
   ├ Historico
   ├ Configuracoes
   │   ├ Hora      → Hora e data / Fuso / Testar sincronia / Sincronizar agora
   │   ├ Alertas   → Moderado / Grave / Esquecida / Soneca / Regra da esquecida
   │   ├ Tela      → Rotacao / Brilho (automatico ou manual)
   │   ├ Som       → ligar/desligar / Testar som
   │   └ Wi-Fi e atualizacao
   └ Diagnostico
```

Name editor: green adds the letter, long green saves, red erases, long red cancels.

## Alerts and the missed-dose rule

A dose is *pending* from its scheduled time until you confirm it. The alert level depends on how late it is (defaults, all editable in **Configuracoes > Alertas**):

| State | When | Screen | Sound |
|---|---|---|---|
| Due | at the scheduled time | green | 1 beep, repeated every 5 min |
| Moderate | 15 min late | yellow | 2 beeps every minute |
| Severe | 60 min late | red, full brightness | 3 fast beeps every 5 s |
| **Missed** | **4 h late** | alert closes | none |

**The missed-dose rule.** When a dose stays unconfirmed for longer than the *Esquecida* time (default 4 hours), ReMed marks it as **missed**: the alert and the sound stop, and the history records it as `ESQUECEU` (a confirmed dose is `TOMOU`). A missed dose is never reminded again, and nothing is taken for you: if you take it late, it simply will not be recorded. The rule is also explained on the device under *Alertas > Regra da esquecida*.

Other rules worth knowing:
- Green confirms the **most delayed** pending dose first. Red snoozes the sound and the alert screen (default 5 min); the home screen keeps showing "dose(s) pendente".
- The thresholds must keep the order *moderate < severe < missed*: the menu only offers valid values.
- A medicine created or edited after a scheduled time does not alert for that earlier time.
- With several times per day (planned for v0.2.0) a dose will also be missed as soon as the next dose of the same medicine is due, whichever comes first.

## Time, time zone and NTP

The system clock is kept in UTC and the DS3231 keeps it across power loss. Sources: RTC at boot, NTP when Wi-Fi is connected, or manual. If there is no RTC the device still works, but needs the time again after every power-off.

- **Time zone:** *Configuracoes > Hora > Fuso*. Choose a preset (Brazil: Noronha UTC-2, Brasilia UTC-3, Manaus UTC-4, Acre UTC-5) or enter a manual offset in 30-minute steps. More zones can be added easily: [docs/ADDING_TIME_ZONES.md](docs/ADDING_TIME_ZONES.md).
- **Testar sincronia** asks an NTP server for the time without changing the clock, and shows the deviation:

  | Color | Meaning |
  |---|---|
  | Green: SINCRONIZADO | deviation of 2 s or less |
  | Yellow: DESVIO PEQUENO | more than 2 s up to 60 s |
  | Red: HORA ERRADA / FALHA | more than 60 s, or an error (no Wi-Fi, DNS failure, timeout, invalid reply) |

- **Sincronizar agora** does the same and then sets the system clock and the RTC. The limits are `NTP_OK_TOLERANCE_MS` and `NTP_WARN_TOLERANCE_S` in `src/config.h`.

The test compares UTC, so a wrong time zone does not show as a deviation: check the displayed local time as well.

## Wi-Fi, serial console and OTA

Wi-Fi is configured over USB for now (on-device and phone setup are planned). In the Serial Monitor (115200, line ending **Newline**):

| Command | What it does |
|---|---|
| `wifi NAME:PASSWORD` | saves the network (split at the **first** colon; open network: `wifi NAME:`) |
| `wifi ssid NAME` then `wifi pass PASSWORD` | for network names that contain a colon |
| `wifi on`, `wifi off`, `wifi forget`, `wifi status` | switch, remove or show the state (never prints the password) |
| `ntp`, `ntp sync` | NTP test, or test and set the clock |
| `time`, `settime YYYY-MM-DD HH:MM`, `diag`, `reboot`, `help` | utilities |

Passwords must have 8 to 63 characters (WPA) or be empty for an open network. Note that the Serial Monitor displays what you type: clear its history if you share screenshots. The Wi-Fi password is stored unencrypted in flash.

**OTA:** once Wi-Fi is connected the board appears in *Tools > Port > Network ports* as `remed`. The password is `OTA_PASSWORD` in `src/config.h`: **change it**. Updating the application keeps your medicines and settings.

## Settings reference

| Setting | Where | Default |
|---|---|---|
| Moderate / severe / missed / snooze times | Configuracoes > Alertas | 15 min / 60 min / 4 h / 5 min |
| Screen rotation | Configuracoes > Tela | `DISPLAY_ROTATION` (0) |
| Brightness | Configuracoes > Tela | automatic |
| Sound on/off | Configuracoes > Som | on |
| Time zone | Configuracoes > Hora | Brasilia (UTC-3) |
| Wi-Fi on/off | Configuracoes > Wi-Fi | on |

Build-time constants (pins, limits, NTP tolerance, default alert times) are in `src/config.h`.

**Bench-testing the alerts quickly:** set `ALERT_UNIT_S = 1` in `src/config.h`. The alert times are then in seconds instead of minutes (15 "min" = 15 s). Set it back to 60 for normal use.

## Project layout

```
ReMed.ino            setup/loop, serial console
partitions.csv       2 OTA slots + 2 MB LittleFS (ESP32-S3, 16 MB flash)
src/config.h         pins, limits, timings
src/hal/             display abstraction: IDisplay, ST7789, SSD1306, none
src/Alerts.*         dose scheduling and alert levels
src/Clock.*          RTC + system time        src/NtpCheck.*  NTP test / sync
src/Net.*            Wi-Fi, SNTP, OTA          src/TimeZones.* time zone table
src/Storage.*        medicines, settings, history (LittleFS + JSON)
src/Ui.*, Screens.*  screen stack and all screens
src/Health.*         hardware self-check
docs/                wiring, roadmap, adding time zones
```

## Contributing and license

See [CONTRIBUTING.md](CONTRIBUTING.md) and [third-party-licenses.md](third-party-licenses.md). ReMed is licensed under the **GNU Affero General Public License v3.0 or later** (`AGPL-3.0-or-later`). Copyright 2026 KnightArch.
