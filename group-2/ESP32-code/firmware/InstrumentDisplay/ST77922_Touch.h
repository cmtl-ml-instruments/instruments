#pragma once
#include <Arduino.h>
#include <Wire.h>

// Shares Wire with the ES8311 codec; initializes hardware only in init().
class ST77922_TOUCH {
public:
  bool init();
  void Set_Rotation(uint8_t r) { rotation_ = r & 3; }
  bool Get_Touch();
  uint8_t max_points = 0;
  struct { uint8_t id[10]{}; uint16_t x[10]{}; uint16_t y[10]{}; } touch;
private:
  bool read(uint16_t reg, uint8_t *data, size_t size);
  uint8_t rotation_ = 0;
};
