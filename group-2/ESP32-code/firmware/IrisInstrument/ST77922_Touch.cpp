#include "ST77922_Touch.h"

bool ST77922_TOUCH::read(uint16_t reg, uint8_t *data, size_t size) {
  Wire.beginTransmission(0x55);
  Wire.write(uint8_t(reg >> 8));
  Wire.write(uint8_t(reg));
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(uint8_t(0x55), size) != size) return false;
  for (size_t i = 0; i < size; ++i) data[i] = Wire.read();
  return true;
}

bool ST77922_TOUCH::init() {
  max_points = 0;
  if (!Wire.begin(38, 39, 400000)) return false;
  Wire.setTimeOut(100);
  pinMode(48, OUTPUT);
  pinMode(47, INPUT);
  digitalWrite(48, LOW);
  delay(100);
  digitalWrite(48, HIGH);
  delay(100);
  // Bound startup so missing touch hardware cannot block wireless/audio.
  const uint32_t started = millis();
  uint8_t status = 0;
  do {
    if (!read(0x0001, &status, 1)) return false;
    if (!(status & 0x0F)) break;
    delay(5);
  } while (uint32_t(millis() - started) < 2000);
  if (status & 0x0F) return false;
  uint8_t count = 0;
  if (!read(0x0009, &count, 1) || !count) return false;
  max_points = min(uint8_t(10), count);
  return true;
}

bool ST77922_TOUCH::Get_Touch() {
  memset(&touch, 0, sizeof(touch));
  if (!max_points) return false;
  uint8_t update = 0;
  if (!read(0x0010, &update, 1) || !(update & 0x08)) return false;
  uint8_t points[70]{};
  if (!read(0x0014, points, size_t(7) * max_points)) return false;
  uint8_t active = 0;
  for (uint8_t i = 0; i < max_points; ++i) {
    const uint8_t *point = points + 7 * i;
    if (!(point[0] & 0x80)) continue;
    uint16_t x = ((point[0] & 0x3F) << 8) | point[1];
    uint16_t y = ((point[2] & 0x3F) << 8) | point[3];
    if (x >= 320 || y >= 480) continue;
    switch (rotation_) {
      case 0: touch.x[active] = x; touch.y[active] = y; break;
      case 1: touch.x[active] = y; touch.y[active] = 319 - x; break;
      case 2: touch.x[active] = 319 - x; touch.y[active] = 479 - y; break;
      case 3: touch.x[active] = 479 - y; touch.y[active] = x; break;
    }
    touch.id[active++] = 1;
  }
  return active != 0;
}
