<!-- SPDX-FileCopyrightText: 2026 KnightArch -->
<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->

# Wiring

Board: ESP32-S3-DevKitC-1 (N16R8). Pins are defined in `src/config.h`. Wire with the USB cable **unplugged** and join every module's ground to the same GND rail. All modules run from **3V3**.

## Connections

| Part | Pin | ESP32-S3 |
|---|---|---|
| **ST7789 1.3" display** | GND / VCC | GND / 3V3 |
| | SCL | GPIO12 |
| | SDA | GPIO11 |
| | RES | GPIO8 |
| | DC | GPIO9 |
| | BLK (backlight) | GPIO14 (or 3V3 for a constant backlight) |
| | CS | not present on most 1.3" modules (`PIN_TFT_CS = -1`) |
| **DS3231 RTC** | VCC / GND | 3V3 / GND |
| | SDA / SCL | GPIO4 / GPIO5 |
| **BH1750 light sensor** | VCC / GND | 3V3 / GND |
| | SDA / SCL | GPIO4 / GPIO5 (same wires as the RTC) |
| | ADDR | unconnected (address 0x23) |
| **Buzzer module** | VCC | **3V3** (not 5V, see below) |
| | SIGNAL | GPIO6 |
| | GND | GND |
| **Buttons** (other leg of each to GND) | black, up | GPIO15 |
| | black, down | GPIO16 |
| | green, OK | GPIO17 |
| | red, back | GPIO18 |
| *Optional:* SSD1306 OLED | VCC / GND / SDA / SCL | 3V3 / GND / GPIO4 / GPIO5 (address 0x3C) |

I2C devices found by the `diag` command should be **0x23** (BH1750) and **0x68** (DS3231), plus **0x57** (the memory chip on the RTC module).

```mermaid
flowchart LR
  ESP[ESP32-S3 DevKitC-1]
  ESP -- "GPIO12 SCL, GPIO11 SDA, GPIO8 RES, GPIO9 DC, GPIO14 BLK" --> TFT[ST7789 display]
  ESP -- "GPIO4 SDA, GPIO5 SCL" --> I2C((I2C bus))
  I2C --> RTC[DS3231 RTC]
  I2C --> LUX[BH1750]
  I2C -. optional .-> OLED[SSD1306 OLED]
  ESP -- "GPIO6" --> BUZ[Buzzer module]
  ESP -- "GPIO15 / 16 / 17 / 18" --> BTN[4 buttons to GND]
```

## Notes and warnings

- **Buzzer module (PNP, marking "2TY" = S8550).** It sounds when its signal is **low**, so the firmware holds the pin **high** when silent (`BUZZER_ACTIVE_LOW = true`). Power it from **3V3**: with VCC at 5V, a 3.3V "high" cannot switch a PNP transistor fully off, and it overheats. Keep the module's VCC disconnected while uploading firmware, because the signal pin floats during an upload.
- **RTC battery (ZS-042 style module).** The board has a charging circuit (diode D2, a 1N4148, plus the 200 ohm resistor R4 marked "201") meant for rechargeable LIR2032 cells. With a normal **CR2032** remove D2 or R4. Power the module from **3V3**, never 5V: at 5V the I2C lines are pulled up to 5V (the ESP32-S3 is 3.3V only) and a LIR2032 would be overcharged. At 3.3V the module cannot fully charge a LIR2032 either, so a CR2032 with the charging diode removed is the simplest choice.
- **Backlight (BLK).** An ESP32-S3 pin should source at most 20 mA. If the backlight draws more, keep BLK on 3V3 (or drive it through a transistor). To measure: put a multimeter in mA mode in series with the BLK wire.
- **Pins not to reuse:** GPIO26-37 (flash and PSRAM on N16R8), GPIO19/20 (USB), GPIO0, 3, 45, 46 (boot/strapping).
- **USB ports:** *TTL/UART* needs **USB CDC On Boot: Disabled**; *OTG/USB* (native) needs **Enabled**.
