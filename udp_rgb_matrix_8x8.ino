#include <Adafruit_NeoPixel.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <SensorQMI8658.hpp>
#include <sys/time.h>
#include <time.h>

#define NEOPIXEL_PIN 14
#define PIXEL_COUNT 64
#define UDP_PORT 2501
#define UDP_REPLY_PORT 4614
#define I2C_SDA 11
#define I2C_SCL 12

const char *wifiSsid = "EloiStreeWifi2G";
const char *wifiPassword = "11234566";
const char *wifiHostname = "ESP32S3MATRIX";

// IF YOU CAN CREATE YOUR OWN WIFI NETWORK, USE IT HERE
// const char *wifiSsid = "UART.LOCAL";
// const char *wifiPassword = "11234566";


Adafruit_NeoPixel matrix(PIXEL_COUNT, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);
SensorQMI8658 accelerometer;
WiFiUDP udp;
uint8_t rgbPacket[PIXEL_COUNT * 3];
uint8_t frameRgb[PIXEL_COUNT * 3];
uint8_t matrixBrightness = 255;
bool udpStarted = false;
bool mdnsStarted = false;
IPAddress lastUdpClientIp;
bool hasUdpClientIp = false;
unsigned long lastIpPrint = 0;
bool accelerometerInitialized = false;
bool accelerometerSampleAvailable = false;
float accelerometerX = 0.0f;
float accelerometerY = 0.0f;
float accelerometerZ = 0.0f;

void show_ip_address_as_led_binary();

void updateAccelerometer() {
  if (accelerometerInitialized && accelerometer.getDataReady()) {
    accelerometerSampleAvailable = accelerometer.getAccelerometer(
      accelerometerX, accelerometerY, accelerometerZ
    );
  }
}

uint8_t scaleBrightness(uint8_t channel) {
  return (static_cast<uint16_t>(channel) * matrixBrightness + 127) / 255;
}

void setFramePixel(uint16_t pixel, uint8_t red, uint8_t green, uint8_t blue) {
  const uint16_t offset = pixel * 3;
  frameRgb[offset] = red;
  frameRgb[offset + 1] = green;
  frameRgb[offset + 2] = blue;
}

void renderFrame() {
  for (uint16_t pixel = 0; pixel < PIXEL_COUNT; pixel++) {
    const uint16_t offset = pixel * 3;
    matrix.setPixelColor(pixel, matrix.Color(
      scaleBrightness(frameRgb[offset]),
      scaleBrightness(frameRgb[offset + 1]),
      scaleBrightness(frameRgb[offset + 2])
    ));
  }
  matrix.show();
}

bool sendUdpReply(const char *message) {
  if (!hasUdpClientIp || udp.beginPacket(lastUdpClientIp, UDP_REPLY_PORT) != 1) {
    return false;
  }
  udp.write(reinterpret_cast<const uint8_t *>(message), strlen(message));
  return udp.endPacket() == 1;
}

void setMatrixColor(uint8_t red, uint8_t green, uint8_t blue) {
  for (uint16_t pixel = 0; pixel < PIXEL_COUNT; pixel++) {
    setFramePixel(pixel, red, green, blue);
  }
  renderFrame();
}

bool startUdpServer() {
  if (!udpStarted) {
    udpStarted = udp.begin(UDP_PORT) == 1;
    if (udpStarted) {
      lastIpPrint = millis();
    }
  }
  return udpStarted;
}

void setRandomColor() {
  for (uint16_t pixel = 0; pixel < PIXEL_COUNT; pixel++) {
    setFramePixel(pixel,
      random(0, 256),
      random(0, 256),
      random(0, 256)
    );
  }
  renderFrame();
}
void setColorToRed() {
  setMatrixColor(255, 0, 0);
}
void setColorToGreen() {
  setMatrixColor(0, 255, 0);
}

void setColorToBlue() {
  setMatrixColor(0, 0, 255);
}

void setColorToYellow() {
  setMatrixColor(255, 255, 0);
}

void setColorToCyan() {
  setMatrixColor(0, 255, 255);
}

void setColorToMagenta() {
  setMatrixColor(255, 0, 255);
}

bool connectToWifi() {
  WiFi.setHostname(wifiHostname);
  Serial.printf("Connecting to Wi-Fi: %s as %s\n", wifiSsid, wifiHostname);
  WiFi.begin(wifiSsid, wifiPassword);
  const unsigned long startTime = millis();
  unsigned long lastProgressTime = startTime;
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 15000) {
    delay(250);
    setMatrixColor(255, 255, 0); // Yellow while connecting to WiFi
    if (millis() - lastProgressTime >= 1000) {
      Serial.print('.');
      lastProgressTime = millis();
    }
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("\nWi-Fi connection failed (status %d).\n", WiFi.status());
    setMatrixColor(128, 0, 128);
    return false;
  }

  Serial.print("\nWi-Fi connected. IP address: ");
  Serial.println(WiFi.localIP());
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  show_ip_address_as_led_binary();
  if (!mdnsStarted) {
    mdnsStarted = MDNS.begin(wifiHostname);
    if (mdnsStarted) {
      Serial.printf("mDNS name: %s.local\n", wifiHostname);
    } else {
      Serial.println("mDNS responder failed to start.");
    }
  }

  if (startUdpServer()) {
    Serial.printf("UDP server listening on port %u.\n", UDP_PORT);
    return true;
  }

  Serial.printf("UDP server failed to start on port %u.\n", UDP_PORT);
  setMatrixColor(128, 0, 128);
  return false;
}

void handleSerialInput() {
  static char commandBuffer[32];
  static size_t commandLength = 0;
  static bool discardUntilNewline = false;

  while (Serial.available() > 0) {
    const char input = Serial.read();
    if (input == '\r') {
      continue;
    }

    if (input == '\n') {
      if (!discardUntilNewline && commandLength == 1 &&
          (commandBuffer[0] == 'R' || commandBuffer[0] == 'r')) {
        Serial.println("Restarting device...");
        Serial.flush();
        ESP.restart();
      } else if (!discardUntilNewline && commandLength > 0) {
        Serial.println("Unknown serial command");
      }
      commandLength = 0;
      discardUntilNewline = false;
      continue;
    }

    if (!discardUntilNewline) {
      if (commandLength < sizeof(commandBuffer) - 1) {
        commandBuffer[commandLength++] = input;
      } else {
        commandLength = 0;
        discardUntilNewline = true;
      }
    }
  }
}

void setup() {
  Serial.begin(9600);
  matrix.begin();
  matrix.setBrightness(255);
  setMatrixColor(255, 0, 0);

  Wire.begin(I2C_SDA, I2C_SCL);
  accelerometerInitialized = accelerometer.begin(
    Wire, QMI8658_L_SLAVE_ADDRESS, I2C_SDA, I2C_SCL
  );
  if (accelerometerInitialized) {
    accelerometer.configAccelerometer(
      SensorQMI8658::ACC_RANGE_4G,
      SensorQMI8658::ACC_ODR_125Hz,
      SensorQMI8658::LPF_MODE_0,
      true
    );
    accelerometer.enableAccelerometer();
    Serial.println("QMI8658 accelerometer ready.");
  } else {
    Serial.println("QMI8658 accelerometer initialization failed.");
  }

  WiFi.mode(WIFI_STA);
  connectToWifi();

}

const int sizeOfBytePackage = 64; // 8*8
const int sizeOfBitPackage = 8; // (8*8)/8
const int bit_color_red = 255;
const int bit_color_green = 0;
const int bit_color_blue = 0;

const int byte_color_red = 0;
const int byte_color_green = 255;
const int byte_color_blue = 0;


void show_ip_address_as_led_binary(){

  IPAddress ip = WiFi.localIP();
  for (uint16_t pixel = 0; pixel < PIXEL_COUNT; pixel++) {
    setFramePixel(pixel, 0, 0, 0);
  }
  for (int i = 0; i < 4; i++) {
    uint8_t octet = ip[i];
    for (int bit = 7; bit >= 0; bit--) {
      bool bitIsOn = (octet >> bit) & 1;
      setFramePixel(i * 8 + (7 - bit),
        bit_color_red * bitIsOn,
        bit_color_green * bitIsOn,
        bit_color_blue * bitIsOn
      );
    }
  }
  renderFrame();

}



void loop() {
  handleSerialInput();
  updateAccelerometer();

  if (WiFi.status() != WL_CONNECTED) {
    setColorToRed();
    if (mdnsStarted) {
      MDNS.end();
      mdnsStarted = false;
    }
    udp.stop();
    udpStarted = false;
    connectToWifi();
    return;
  }

  if (!startUdpServer()) {
    setMatrixColor(128, 0, 128);
    delay(1000);
    return;
  }

  if (millis() - lastIpPrint >= 5000) {
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    lastIpPrint = millis();
  }

  const int packetSize = udp.parsePacket();
  if (packetSize <= 0) {
    return;
  }
  lastUdpClientIp = udp.remoteIP();
  hasUdpClientIp = true;
  // Serial.print("UDP received ");
  // Serial.print(packetSize);
  // Serial.print(" bytes from ");
  // Serial.print(udp.remoteIP());
  // Serial.print(':');
  // Serial.println(udp.remotePort());

  if (packetSize == 3) {
    uint8_t request[3];
    const int bytesRead = udp.read(request, sizeof(request));
    char reply[80];

    if (bytesRead != sizeof(request) || request[2] != '\n') {
      snprintf(reply, sizeof(reply), "ERR,expected_two_chars_and_newline\n");
    } else {
      switch (request[0]) {
        case 'T':
        case 't': 
            snprintf(reply, sizeof(reply), "%lu\n", (unsigned long)millis());
            break;
        case 'A':
        case 'a':
          if (!accelerometerInitialized) {
            snprintf(reply, sizeof(reply), "A,unavailable,qmi8658_init_failed\n");
          } else if (!accelerometerSampleAvailable) {
            snprintf(reply, sizeof(reply), "A,unavailable,no_sample\n");
          } else {
            snprintf(reply, sizeof(reply), "A,%.3f,%.3f,%.3f\n",
              accelerometerX, accelerometerY, accelerometerZ);
          }
          break;
        default:
          snprintf(reply, sizeof(reply), "ERR,unknown_command\n");
          break;
      }
    }

    if (sendUdpReply(reply)) {
      Serial.printf("UDP command reply sent to %s:%u\n", lastUdpClientIp.toString().c_str(), UDP_REPLY_PORT);
    } else {
      Serial.println("Failed to send UDP command reply.");
    }
  } else if (packetSize == 1) {
    const int bytesRead = udp.read(rgbPacket, 1);
    if (bytesRead == 1) {
      matrixBrightness = rgbPacket[0];
      renderFrame();
      Serial.printf("Brightness set to %u\n", matrixBrightness);
    }
  } else if (packetSize == sizeOfBitPackage) {
    const int bytesRead = udp.read(rgbPacket, sizeOfBitPackage);
    // Bits are read most-significant first, left to right within each byte.
    if (bytesRead == sizeOfBitPackage) {
      Serial.print("8-byte mask: ");
      for (uint16_t byteIndex = 0; byteIndex < sizeOfBitPackage; byteIndex++) {
        Serial.printf("%02X ", rgbPacket[byteIndex]);
      }
      Serial.println();
      for (uint16_t pixel = 0; pixel < PIXEL_COUNT; pixel++) {
        const uint8_t bitMask = 1 << (7 - (pixel % 8));
        const bool pixelIsOn = (rgbPacket[pixel / 8] & bitMask) != 0;
        setFramePixel(pixel,
          bit_color_red * pixelIsOn,
          bit_color_green * pixelIsOn,
          bit_color_blue * pixelIsOn
        );
      }
      renderFrame();
    }
  } else if (packetSize == sizeOfBytePackage) {
    const int bytesRead = udp.read(rgbPacket, sizeOfBytePackage);
    if (bytesRead == sizeOfBytePackage) {
      for (uint16_t pixel = 0; pixel < PIXEL_COUNT; pixel++) {
        const uint8_t intensity = rgbPacket[pixel];
        setFramePixel(pixel,
          byte_color_red * intensity / 255,
          byte_color_green * intensity / 255,
          byte_color_blue * intensity / 255
        );
      }
      renderFrame();
    }
  } else if (packetSize == PIXEL_COUNT * 3) {
    const int bytesRead = udp.read(rgbPacket, sizeof(rgbPacket));
    if (bytesRead == sizeof(rgbPacket)) {
      for (uint16_t pixel = 0; pixel < PIXEL_COUNT; pixel++) {
        const uint16_t offset = pixel * 3;
        setFramePixel(pixel,
          rgbPacket[offset],
          rgbPacket[offset + 1],
          rgbPacket[offset + 2]
        );
      }
      renderFrame();
    }
  } else {
    while (udp.available()) {
      udp.read();
    }
  }
}
