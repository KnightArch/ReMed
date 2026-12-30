# ReMed v0.1.0 - lembrete de medicamentos (ESP32-S3)

Firmware skeleton: display abstraction (ST7789 / SSD1306 / none), tree menu, medicine
registry (10, configurable up to 100), 3-level alerts, RTC + NTP, hardware self-check,
OTA. **Not yet compiled or tested on hardware** - expect to fix a few small things on the
first build.

## Wiring

| Part | Pin |
|---|---|
| ST7789 SCL / SDA | GPIO12 / GPIO11 |
| ST7789 DC / RES / BLK | GPIO9 / GPIO8 / GPIO14 (or BLK to 3V3) |
| ST7789 CS | none on most 1.3" modules (`PIN_TFT_CS = -1`) |
| DS3231 + BH1750 (+ OLED) SDA / SCL | GPIO4 / GPIO5, all VCC to 3V3 |
| Buzzer | GPIO6 -> 1k -> 2N2222 base; emitter GND; buzzer + to 5V, buzzer - to collector |
| Buttons (other leg to GND) | GPIO15 up (black), 16 down (black), 17 OK (green), 18 back (red) |

2N2222 pinout depends on the package (metal can vs TO-92 PN2222): check the datasheet.
A 1N4148 across the buzzer (cathode to 5V) is optional protection.
With `ARDUINO_USB_CDC_ON_BOOT=1`, serial and upload use the port labelled **USB**, not **UART**.

## Build / upload
```
pio run -t upload          # first time, by cable
pio device monitor
pio run -e esp32s3_ota -t upload   # later, wireless (needs Wi-Fi configured)
```
Change `OTA_PASSWORD` in `src/config.h` and `--auth=` in `platformio.ini` together.

## Using it
- First boot: asks for date/time (starts from the firmware build time).
- Buttons: black = up/down (hold to repeat), green = OK, red = back.
  Name editor: green adds a letter, long green saves, red erases, long red cancels.
- Alerts: due (0-15 min late) one beep every 5 min, moderate (15-60) double beep every
  minute on yellow, severe (60+) triple beep every 5 s on red. After 4 h it is logged as missed.
  Green = taken, red = snooze 5 min.
- Wi-Fi (until the on-device setup arrives): over USB serial send `wifi NAME|PASSWORD`.
- Other serial commands: `help`, `diag`, `time`, `settime YYYY-MM-DD HH:MM`, `wifi on|off`, `reboot`.

## Failure behavior
Every part reports to `Health`. Missing RTC / light sensor / Wi-Fi, a failed filesystem or
a dead display never stop the firmware; the cause and what to check appears in
Menu > Diagnostico, on the serial port, and a "!" shows on Home.

## Known limits of v0.1
- On-device Wi-Fi setup, phone portal, BLE time sync: not implemented yet.
- Medicines repeat by weekday; one-off dates are not supported yet.
- UI text is ASCII Portuguese (the default font has no accents).
- Wi-Fi password is stored unencrypted in flash.
