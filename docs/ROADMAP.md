<!-- SPDX-FileCopyrightText: 2026 KnightArch -->
<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->

# Roadmap

Planned versions and the decisions already taken. Dates are not promised; versions are built in this order.

| Version | Content |
|---|---|
| **0.1.5** | SPDX headers, Wi-Fi serial command fix, NTP test and sync, settings menus (alert times, manual brightness), time zone presets, documentation |
| **0.2.0** | Multiple times per medicine, scrolling Home list |
| **0.2.1** | Screen protection (burn-in, dimming, sleep, e-ink refresh) |
| **0.3.0** | Fonts with accents, string tables, languages (pt-BR first, then English) |
| **0.4.0** | Wi-Fi setup on the device (scan, list, password with the letter picker) |
| **0.5.0** | Wi-Fi setup from the phone (QR code, captive portal, BLE provisioning) |
| **0.6.0** | Update check with confirmation, then download and install |
| **Later** | BLE time sync, battery operation and charge indicator, GPS |

## 0.2.0: Home list and multiple times

**Home list**
- Shows the doses of the **current 12-hour cycle**: 00:00-11:59 and 12:00-23:59 (the list flips at noon and midnight).
- Pending doses are highlighted. A taken dose is dimmed and removed from the list after a configurable time between **5 and 120 minutes** (setting: how long to show taken doses). It stays in *Historico*.
- When the list does not fit: an arrow pointing down (or up) shows that there are more lines, plus a scroll bar. Scrolling is manual (black buttons) or automatic, page by page, selected in *Configuracoes > Tela*.

**Multiple times per medicine**
- Each medicine has up to 24 times a day, combined with the weekday mask that exists today. A generator offers "every N hours from HH:MM" for 1, 2, 3, 4, 6, 8 and 12 hours.
- **Quantity** stays "units taken at once" (one value per medicine). It is not the daily frequency.
- Existing medicines are converted automatically.
- One-off dates (a specific calendar date) are planned together with this feature.

**Missed-dose rule (extended).** A dose is missed when the configured *Esquecida* time has passed **or** when the next dose of the same medicine is due, whichever comes first. The current rule (a fixed time) is documented in the README and on the device (*Alertas > Regra da esquecida*); the new rule will update both.

## 0.2.1: Screen protection

Each display class reports its technology, and each technology gets its own defaults. Any button press, or a dose that becomes due, wakes the screen.

| Technology | Protection |
|---|---|
| **IPS LCD** (ST7789) | No real burn-in, but the backlight ages. After a configurable time of no input the screen dims. Options: 15 s, 30 s, 1 min, 2 min, 5 min, 10 min, 30 min or **always on**. |
| **OLED** (SSD1306) | Burns in, so protection is **on by default**: **pixel shifting** (the whole image moves by a few pixels periodically), **dimming** and **sleep** (screen off). The same timeout options up to 5 minutes, and **no "always on"**. |
| **E-ink** | No burn-in. Options: periodic automatic refresh on/off, **partial or full refresh** when the panel supports it, and a configurable **minimum time between updates** (default one minute, configurable instead of fixed). Multicolor (tri-color) panels usually allow only slow full refreshes (about 15 s), so they get stricter defaults and fewer screen updates. |

## 0.3.0: Fonts and languages

- Fonts with Latin accents (U8g2 or custom Adafruit GFX fonts). Check the license of every font before bundling it ([third-party-licenses.md](../third-party-licenses.md)).
- All user-visible text moves to string tables; *Configuracoes > Idioma* selects the language. Time zone and region names are keyed by the zone `id`, see [ADDING_TIME_ZONES.md](ADDING_TIME_ZONES.md).
- All the time zones of the world can then be added with their translated names.

## Later

- **GPS:** an optional time source; it can also **warn** when the position suggests a different time zone from the configured one. It never changes the setting by itself.
- **BLE time sync:** iPhone supports the standard Current Time Service; Android needs a small companion app.
- **Battery operation:** protection, charger and boost converter, with a battery indicator.
- **Daylight saving time** rules for time zones (see ADDING_TIME_ZONES.md).
