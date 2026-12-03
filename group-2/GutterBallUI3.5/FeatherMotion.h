#pragma once
// FeatherMotion.h: receives the Feather's IMU packets over ESP-NOW and turns them into the
// smoothed tilt and activity values that iris uses.
//   - Receiving: rebuilt from WirelessNoteReceiver.ino (same callback, queue, decode and freshness check)
//   - Smoothing: the same math as the wired readImu() (m/s^2 -> g, then smoothed tilt and activity)
//
// Use:
//   setup(): featherMotion::begin();      //starts the ESP-NOW receiver
//   loop():  featherMotion::update();     //reads any new packets (call often, e.g. every 10 ms)
//            featherMotion::fresh()       //true if a packet arrived in the last 500 ms
//            featherMotion::features      //.tiltX .tiltY .tiltZ (g) and .activity (rad/s)
//            featherMotion::latest.packet.axes   //newest raw reading: ax ay az (m/s^2), gx gy gz (rad/s)
//
// Needs the InstrumentSensorLink library (SensorPacket.h) in Arduino/libraries.

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_arduino_version.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <SensorPacket.h>

namespace featherMotion {

//Station MAC of the paired Feather (from WirelessNoteReceiver.ino). Packets from any other board
//are ignored. Update this if the Feather is replaced.
constexpr uint8_t FEATHER_MAC[6] = {0xF0, 0x9E, 0x9E, 0x74, 0x26, 0x90};

constexpr float GRAVITY = 9.80665f;          //m/s^2 in 1 g
constexpr float TILT_SMOOTHING = 0.1f;       //same as the wired IMU: lower = smoother but slower
constexpr float ACTIVITY_SMOOTHING = 0.02f;  //same as the wired IMU: averages spin over about half a second

//One packet plus when it arrived (by this board's clock)
struct Received {
  sensorlink::Packet packet;
  uint32_t receivedMs;
};

//The smoothed values iris uses
struct Features {
  float tiltX = 0, tiltY = 0, tiltZ = 0;  //g
  float activity = 0;                     //rad/s
};

inline Received latest{};          //newest accepted packet
inline Features features{};        //smoothed tilt and activity
inline bool haveSample = false;    //true once any packet has been accepted
inline bool radioReady = false;    //true once begin() has started ESP-NOW
inline QueueHandle_t incoming = nullptr;   //hands packets from the radio task to update()

//Runs on the Wi-Fi task whenever a packet arrives. It only copies the packet into the queue;
//checking and smoothing happen in update(), on the main loop.
//(ESP32 Arduino core 3.x and 2.x give the sender's MAC address in different ways.)
#if ESP_ARDUINO_VERSION_MAJOR >= 3
inline void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int length) {
  const uint8_t *mac = info ? info->src_addr : nullptr;
#else
inline void onReceive(const uint8_t *mac, const uint8_t *data, int length) {
#endif
  if (!mac || memcmp(mac, FEATHER_MAC, 6) != 0) return;     //not our Feather
  if (length != sizeof(sensorlink::Packet)) return;         //wrong size: not a sensor packet
  Received row;
  memcpy(&row.packet, data, sizeof(row.packet));
  row.receivedMs = millis();
  xQueueSend(incoming, &row, 0);   //0 = don't wait; if the queue is full the packet is dropped
}

//Starts the radio on the shared channel and listens for the Feather. Returns false if it fails.
inline bool begin() {
  if (radioReady) return true;
  if (!sensorlink::selfTest()) return false;   //checks the packet format code works
  incoming = xQueueCreate(32, sizeof(Received));
  if (!incoming) return false;
  if (!WiFi.mode(WIFI_STA)) return false;      //ESP-NOW runs on the Wi-Fi radio, without joining a network
  WiFi.setSleep(false);                        //keeps the radio awake so packets aren't missed
  radioReady = esp_wifi_set_channel(sensorlink::CHANNEL, WIFI_SECOND_CHAN_NONE) == ESP_OK &&
               esp_now_init() == ESP_OK &&
               esp_now_register_recv_cb(onReceive) == ESP_OK;
  return radioReady;
}

//Takes every waiting packet out of the queue, checks it, and updates latest and features.
inline void update() {
  Received row;
  for (unsigned count = 0; incoming && count < 32 && xQueueReceive(incoming, &row, 0) == pdTRUE; ++count) {
    sensorlink::Packet packet;
    if (!sensorlink::decode(reinterpret_cast<const uint8_t *>(&row.packet), sizeof(row.packet), packet)) continue;

    //Skip a repeated or out-of-order packet from the same Feather boot
    if (haveSample && packet.session == latest.packet.session) {
      const uint32_t step = packet.sequence - latest.packet.sequence;   //unsigned math handles wrap-around
      if (step == 0 || step >= 0x80000000u) continue;
    }

    latest = row;

    float ax = packet.axes[0] / GRAVITY;
    float ay = packet.axes[1] / GRAVITY;
    float az = packet.axes[2] / GRAVITY;
    float gx = packet.axes[3];
    float gy = packet.axes[4];
    float gz = packet.axes[5];
    float spin = sqrtf(gx * gx + gy * gy + gz * gz);

    if (!haveSample) {   //first packet: start at the real values instead of sliding up from 0
      features.tiltX = ax;
      features.tiltY = ay;
      features.tiltZ = az;
      features.activity = spin;
      haveSample = true;
    } else {
      features.tiltX += TILT_SMOOTHING * (ax - features.tiltX);
      features.tiltY += TILT_SMOOTHING * (ay - features.tiltY);
      features.tiltZ += TILT_SMOOTHING * (az - features.tiltZ);
      features.activity += ACTIVITY_SMOOTHING * (spin - features.activity);
    }
  }
}

//True if a packet arrived recently (sensorlink::STALE_MS = 500 ms)
inline bool fresh() {
  return radioReady && haveSample && millis() - latest.receivedMs < sensorlink::STALE_MS;
}

}  // namespace featherMotion
