ReMed - Arduino IDE 2.x sketch (board: ESP32-S3-DevKitC-1 N16R8: 16 MB flash, 8 MB octal PSRAM)

1) Boards Manager: "esp32 by Espressif Systems" 2.0.17 or 3.x (code supports both).
2) Library Manager: Adafruit GFX Library, Adafruit ST7735 and ST7789 Library, Adafruit SSD1306,
   RTClib (Adafruit), BH1750 (Christopher Laws), ArduinoJson 7.x (+ dependencies).
3) Tools menu:
     Board:                  ESP32S3 Dev Module
     USB CDC On Boot:        Enabled  (cable in the port labelled OTG/USB)  | Disabled (cable in TTL/UART)
     CPU Frequency:          240MHz (WiFi)
     Core Debug Level:       None
     Erase All Flash...:     Disabled
     Flash Mode:             QIO 80MHz
     Flash Size:             16MB (128Mb)
     Partition Scheme:       16M Flash (3MB APP/9.9MB FATFS)   <- partitions.csv in this folder overrides it
     PSRAM:                  OPI PSRAM   (never "QSPI PSRAM" on this board)
     Upload Mode:            UART0 / Hardware CDC
     Upload Speed:           921600 (use 460800 if uploads fail)
     USB Mode:               Hardware CDC and JTAG
4) Upload, then Serial Monitor at 115200, line ending Newline.
If the board is not detected: hold BOOT, tap RESET, release BOOT, then upload.
