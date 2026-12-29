# UDP to ESP32-S3 Matrix 8×8

> Vibe-coded Arduino code to control an 8×8 RGB matrix via UDP.

The device connects to the Wi-Fi hotspot `UART.LOCAL` using the password `11234566`.

It then displays its IP address in binary on the LED matrix and advertises itself via mDNS as `ESP32S3MATRIX.local`.

The UDP server listens on port `2501` and expects packets of one of the following sizes:

- **8 bytes:** 64 bits representing the LEDs, from left to right.
- **64 bytes:** LED intensity values (0–255).
- **192 bytes:** RGB array of bytes (3 bytes per LED).

**Manual:** [📕](https://spotpear.com/wiki/ESP32-S3FH4R2-Matrix-8x8-RGB-LED-WiFi-Bluetooth-QST-Attitude-Gyro-Sensor-QMI8658C-Arduino-Python-ESP-IDF.html)    
**The one I purchased:** [💵](https://nl.aliexpress.com/item/1005007792280472.html)    
**Name:** ESP32-S3 Matrix 8x8 RGB LED Development Board 

