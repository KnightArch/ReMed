# Third-party licenses

ReMed is licensed under the **GNU Affero General Public License v3.0 (AGPL-3.0)**; see `LICENSE`.

This repository does **not** contain copies of the libraries below. They are installed separately through the Arduino IDE (Boards Manager and Library Manager). However, a compiled firmware image (`.bin`) **does include** them, so if you distribute binaries you must also comply with their licenses (keep the copyright notices and license texts, and for LGPL components provide the source or the means to relink). Each library ships its own full license text in its folder (for example `libraries/<name>/license.txt`).

This list is a good-faith summary for convenience. It is not legal advice. When in doubt, check the license file of the exact version you use.

## Components included in the firmware

| Component | Used for | License | Source |
|---|---|---|---|
| Arduino core for the ESP32 (arduino-esp32, Espressif) | Arduino API, Wi-Fi, ArduinoOTA, LittleFS, Wire, SPI, LEDC | LGPL-2.1-or-later | https://github.com/espressif/arduino-esp32 |
| ESP-IDF (Espressif) and its bundled components | Underlying SDK: FreeRTOS, lwIP, mbedTLS, SNTP, drivers | Apache-2.0 for ESP-IDF itself; bundled components have their own licenses (for example FreeRTOS: MIT, lwIP: BSD-3-Clause, littlefs: BSD-3-Clause) | https://github.com/espressif/esp-idf |
| Adafruit GFX Library | Text and graphics primitives (includes the classic built-in 5x7 font) | BSD | https://github.com/adafruit/Adafruit-GFX-Library |
| Adafruit ST7735 and ST7789 Library | ST7789 IPS display driver | MIT | https://github.com/adafruit/Adafruit-ST7735-Library |
| Adafruit SSD1306 | SSD1306 OLED display driver | BSD | https://github.com/adafruit/Adafruit_SSD1306 |
| Adafruit BusIO | I2C/SPI helper used by the Adafruit libraries | MIT | https://github.com/adafruit/Adafruit_BusIO |
| RTClib (Adafruit) | DS3231 real-time clock | MIT | https://github.com/adafruit/RTClib |
| BH1750 (Christopher Laws) | BH1750 ambient light sensor | MIT | https://github.com/claws/BH1750 |
| ArduinoJson (Benoit Blanchon) | Storing medicines and settings as JSON | MIT | https://github.com/bblanchon/ArduinoJson |

**Versions.** The firmware was built with the esp32 core 3.3.x and also targets 2.0.17. Record the exact library versions used for each release in the release notes.

## Compatibility with AGPL-3.0

- **MIT and BSD** licenses are permissive and compatible with AGPL-3.0, as long as their copyright notices and license texts are kept.
- **Apache-2.0** (ESP-IDF) is compatible with GPLv3 and AGPLv3 (one direction: Apache-2.0 code may be included in an AGPL-3.0 work).
- **LGPL-2.1-or-later** (Arduino core) can be used under LGPL-3.0, which allows combining with AGPL-3.0 works. When you distribute a firmware binary, the AGPL source obligation already gives recipients the source needed to rebuild and reflash it.

## Under consideration (not included yet)

These are possible future additions. Check their licenses before adding them, and move them to the table above once they are used.

| Component | Planned use | Note |
|---|---|---|
| U8g2 / U8g2_for_Adafruit_GFX | Fonts with accented characters for multiple languages | The library code is BSD-2-Clause, but **each font has its own license** (some public domain, some other terms). Verify every font you bundle. |
| E-ink display drivers (for example GxEPD2) | Optional e-ink display | License not verified yet. |
| GPS module library | Optional time source | Not selected yet. |

## Development tools (not distributed with the firmware)

Arduino IDE 2.x, Arduino CLI, the Espressif toolchain and the Arduino boards/libraries managers are used to build the project. They are not part of this repository.

## Keeping this file up to date

- When you add or remove a library, update the table in the same pull request.
- Copy the license name from the library's own `license.txt` / `LICENSE`, not from memory.
- For a release that includes `.bin` files, attach the license texts of every component in the table.
