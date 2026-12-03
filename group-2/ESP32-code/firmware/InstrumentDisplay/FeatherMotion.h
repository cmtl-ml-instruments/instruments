#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/queue.h>
#include <SensorPacket.h>

namespace featherMotion {
constexpr uint8_t senderMac[] = {0xF0, 0x9E, 0x9E, 0x74, 0x26, 0x90};

struct Features {
  float tiltX = 0;
  float tiltY = 0;
  float tiltZ = 0;
  float activity = 0; // Smoothed magnitude of angular velocity, in rad/s.

  void apply(const sensorlink::Packet &packet) {
    const float *axis = packet.axes;
    tiltX += 0.1f * (axis[0] / 9.81f - tiltX);
    tiltY += 0.1f * (axis[1] / 9.81f - tiltY);
    tiltZ += 0.1f * (axis[2] / 9.81f - tiltZ);
    const float spin = sqrtf(axis[3] * axis[3] + axis[4] * axis[4] + axis[5] * axis[5]);
    activity += 0.02f * (spin - activity);
  }
};

struct Received {
  sensorlink::Packet packet;
  uint32_t receivedMs;
};

// The radio callback publishes one snapshot. The GUI loop owns the filters.
static QueueHandle_t inbox = nullptr;
static Received latest{};
static bool haveSample = false;
static Features features;

inline void receive(const esp_now_recv_info_t *info, const uint8_t *data, int size) {
  if (!info || !info->src_addr || memcmp(info->src_addr, senderMac, sizeof(senderMac)) != 0 ||
      size != static_cast<int>(sizeof(sensorlink::Packet))) return;
  Received received{};
  if (!sensorlink::decode(data, size, received.packet)) return;
  received.receivedMs = millis();
  xQueueOverwrite(inbox, &received);
}

inline bool begin() {
  inbox = xQueueCreate(1, sizeof(Received));
  if (!inbox || !WiFi.mode(WIFI_STA)) return false;
  WiFi.setSleep(false);
  String receiverMac = WiFi.macAddress();
  if (receiverMac == "00:00:00:00:00:00") {
    uint8_t address[6];
    if (esp_wifi_get_mac(WIFI_IF_STA, address) == ESP_OK) {
      char formatted[18];
      snprintf(formatted, sizeof(formatted), "%02X:%02X:%02X:%02X:%02X:%02X",
               address[0], address[1], address[2], address[3], address[4], address[5]);
      receiverMac = formatted;
    }
  }
  Serial.printf("[ESP-NOW] Receiver MAC: %s, channel %u\n",
                receiverMac.c_str(), unsigned(sensorlink::CHANNEL));
  return esp_wifi_set_channel(sensorlink::CHANNEL, WIFI_SECOND_CHAN_NONE) == ESP_OK &&
         esp_now_init() == ESP_OK && esp_now_register_recv_cb(receive) == ESP_OK;
}

inline bool fresh() {
  return haveSample && uint32_t(millis() - latest.receivedMs) < sensorlink::STALE_MS;
}

inline void update() {
  Received current;
  if (!inbox || xQueueReceive(inbox, &current, 0) != pdTRUE ||
      uint32_t(millis() - current.receivedMs) >= sensorlink::STALE_MS) return;
  const bool sameSession = haveSample && latest.packet.session == current.packet.session;
  if (sameSession) {
    const uint32_t step = current.packet.sequence - latest.packet.sequence;
    if (step == 0 || step >= 0x80000000u) return;
  }
  if (!sameSession || !fresh()) features = Features{};
  latest = current;
  haveSample = true;
  features.apply(current.packet);
}
}
