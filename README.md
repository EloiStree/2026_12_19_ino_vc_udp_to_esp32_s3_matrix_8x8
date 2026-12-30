# UDP to ESP32-S3 Matrix 8×8

> Vibe-coded Arduino code to control an 8×8 RGB matrix via UDP.

The device connects to its configured Wi-Fi network. After connecting, the matrix displays one randomly selected solid color: red, green, blue, cyan, yellow, or purple.

If Wi-Fi is unavailable, the device keeps retrying every 15 seconds without rebooting.

The device does not display or print its IP address. It advertises itself via mDNS as `ESP32S3MATRIX.local`.

The UDP server listens on port `2501` and expects packets of one of the following sizes:

- **8 bytes:** 64 bits representing the LEDs, from left to right.
- **64 bytes:** LED intensity values (0–255).
- **192 bytes:** RGB array of bytes (3 bytes per LED).

**Manual:** [📕](https://spotpear.com/wiki/ESP32-S3FH4R2-Matrix-8x8-RGB-LED-WiFi-Bluetooth-QST-Attitude-Gyro-Sensor-QMI8658C-Arduino-Python-ESP-IDF.html)    
**The one I purchased:** [💵](https://nl.aliexpress.com/item/1005007792280472.html)    
**Name:** ESP32-S3 Matrix 8x8 RGB LED Development Board 



Install:

Download Arduino V2
[<img width="897" height="416" alt="{11D32E84-1EB4-4165-ACB4-DDA530E73381}" src="https://github.com/user-attachments/assets/63eb1949-d17f-406f-b097-51e62ee44740" />](https://www.arduino.cc/en/software/)
Download: https://www.arduino.cc/en/software/
Guide: https://docs.arduino.cc/software/ide-v2/tutorials/getting-started/ide-v2-downloading-and-installing/

ESP32 Espressif   
<img width="243" height="226" alt="{2F6DE9B0-8DFD-4BCA-B861-8D598F48EEC3}" src="https://github.com/user-attachments/assets/4a359115-edda-4498-9efa-d356afc0d28a" />

Adafruit NeoPixel   
[<img width="279" height="246" alt="{C11879D4-83A2-4425-B8F0-EFF19D4A6623}" src="https://github.com/user-attachments/assets/d3e4c4e2-3d3c-49fe-a8fa-666b25175399" />](https://github.com/adafruit/Adafruit_NeoPixel)   
https://github.com/adafruit/Adafruit_NeoPixel   


Create a WiFi Hotspot
<img width="716" height="624" alt="{16FA623A-E8BD-466C-B6B6-A3D8E160946F}" src="https://github.com/user-attachments/assets/242532d2-9be4-4002-8d81-fd4ee7109dcf" />

