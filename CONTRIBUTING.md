# Contributing to ReMed

Thank you for your interest in ReMed, an ESP32-S3 medicine reminder with a display, an RTC, sound alerts and Wi-Fi/OTA. Bug reports, ideas, documentation fixes and code are all welcome.

> **Safety notice.** ReMed is a hobby project. It is **not a certified medical device** and must not be the only safeguard for anyone's medication. Changes that touch the alert logic (`Alerts.cpp`), the schedule calculation or storage need extra care, and the pull request must describe how you tested them.

## License of your contributions

ReMed is licensed under the **GNU Affero General Public License v3.0 (AGPL-3.0)**. By submitting a contribution (code, documentation, translations), you agree that it is licensed under the same license, and that you have the right to submit it. Please do not copy code from projects with an incompatible license; see [third-party-licenses.md](third-party-licenses.md).

Optionally, sign off your commits (`git commit -s`) to confirm the [Developer Certificate of Origin](https://developercertificate.org/).

## Reporting a bug

Open an issue and include:

1. **Firmware version:** shown in the title of the boot screen and as `REMED_VERSION` in `src/config.h`.
2. **Environment:** Arduino IDE version, the esp32 core version (2.0.17 or 3.x) and the library versions.
3. **Hardware:** the exact board (for example ESP32-S3-DevKitC-1 N16R8), display model, RTC and buzzer module.
4. **Tools menu settings** that differ from the defaults in `README.md`.
5. **Diagnostics:** the output of the `diag` command (Serial Monitor, 115200 baud, line ending "Newline") or a photo of Menu > Diagnostico.
6. **What you expected and what happened**, plus the steps to reproduce.
7. A photo of the wiring for hardware problems.

Never paste Wi-Fi passwords or OTA passwords in an issue.

## Suggesting a feature

Open an issue describing the problem you want to solve (not only the solution). Features that need new hardware should say what the part costs and whether it is easy to buy.

## Development setup

- **Arduino IDE 2.x** with **esp32 by Espressif** (the code must build on both **2.0.17** and **3.x**).
- Libraries from the Library Manager: Adafruit GFX, Adafruit ST7735 and ST7789, Adafruit SSD1306, RTClib, BH1750 (Christopher Laws), ArduinoJson 7.x.
- The Tools menu settings for the ESP32-S3 N16R8 are listed in `README.md`. `partitions.csv` in the sketch folder defines the OTA and LittleFS layout.

## Code guidelines

- **License header.** Every new source file (`.ino`, `.cpp`, `.h`) starts with these two lines, with the year and your name or handle on the first line:
  ```cpp
  // SPDX-FileCopyrightText: 2026 Your Name
  // SPDX-License-Identifier: AGPL-3.0-or-later
  ```
  Do not add this header to third-party code.
- **Hardware abstraction.** The UI talks to `IDisplay` and uses semantic `Style` values, never raw colors or driver calls. A new display is a new class in `src/hal/`.
- **Graceful degradation.** Every hardware dependency must report to `Health` and keep the firmware running when the part is missing or fails. The message must say what to check (pins, power, wiring).
- **No blocking code in `loop()`.** Use timers based on `millis()`. Short `delay()` calls are acceptable only during start-up.
- **Menu depth.** Keep the menu tree at a maximum depth of four levels, and keep it usable with the four buttons (up, down, OK, back).
- **Configuration.** Pins, limits and timings go in `src/config.h`, not scattered in the code.
- **Compatibility.** Anything that depends on the Arduino-ESP32 core version (for example PWM) goes through a small helper such as `src/Pwm.h`.
- **Slow or network work.** Anything that can take more than a few milliseconds (DNS, NTP, HTTP) runs in its own FreeRTOS task, like `NtpCheck`, and hands the result to the main loop.
- **Time zones.** Add zones only by appending to the table in `src/TimeZones.cpp`, following [docs/ADDING_TIME_ZONES.md](docs/ADDING_TIME_ZONES.md).
- **Screen text.** Until the font and language refactor lands, UI strings are Portuguese without accents (the built-in font is ASCII only). Keep strings short: the target is 20 columns.
- **Safety of the hardware.** Do not change pin assignments or drive modes without checking the board for strapping and reserved pins. A wrong buzzer idle level can overheat a transistor.

## Testing

There are no automated tests yet. Before opening a pull request, check on real hardware (or say clearly what you could not test):

1. The sketch compiles without warnings you introduced, on core 2.0.17 and 3.x if possible.
2. The boot screen and Menu > Diagnostico show the expected status for every part.
3. The menu navigation works with all four buttons, and the home screen updates the clock without flicker.
4. For alert changes: an alert on schedule, snooze, taken, missed, and a power cycle with a pending dose.
5. For storage changes: the data survives a reboot, and an OTA update keeps medicines and settings.

## Pull requests

- Keep each pull request focused on one change.
- Update the documentation (`README.md`, `docs/`) when behavior, wiring or settings change.
- Update `CHANGELOG.md`, and bump `REMED_VERSION` in `src/config.h` for user-visible changes (version numbers follow `MAJOR.MINOR.PATCH`).
- Add any new library to [third-party-licenses.md](third-party-licenses.md). It must be compatible with AGPL-3.0.
- Describe what changed, why, and how you tested it, including the hardware you used.
- Use clear commit messages in the imperative mood, for example "Fix buzzer idle level on active-low modules".

## Behavior

Be respectful and constructive. Assume good intentions, give specific feedback, and remember that many contributors are hobbyists learning as they go.
