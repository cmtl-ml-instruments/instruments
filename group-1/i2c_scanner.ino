#include <Wire.h>

// Common (SDA, SCL) pin pairs for 2.8" ESP32-S3 display JST I2C ports
const int pinPairs[][2] = {
  {16, 15},  // ES3C28P / common 2.8" ESP32-S3
  {15, 16},  // CrowPanel 2.8" (swapped)
  {11, 10},  // Waveshare 2.8"
  {15, 7},   // Waveshare 2.8" C
  {8, 9}     // ESP32-S3 default
};

void scanPins(int sda, int scl) {
  Wire.end();
  Wire.begin(sda, scl);
  Wire.setClock(100000); // 100 kHz recommended for BNO055
  delay(50);

  Serial.printf("\nScanning SDA=%d, SCL=%d:\n", sda, scl);
  bool found = false;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  Found device at 0x%02X", addr);
      if (addr == 0x28 || addr == 0x29) Serial.print("  <-- BNO055!");
      Serial.println();
      found = true;
    }
  }

  if (!found) {
    Serial.println("  (no devices)");
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n--- DIRECT I2C PIN SCANNER ---");

  int numPairs = sizeof(pinPairs) / sizeof(pinPairs[0]);
  for (int i = 0; i < numPairs; i++) {
    scanPins(pinPairs[i][0], pinPairs[i][1]);
  }

  Serial.println("\n--- SCAN COMPLETE ---");
}

void loop() {}