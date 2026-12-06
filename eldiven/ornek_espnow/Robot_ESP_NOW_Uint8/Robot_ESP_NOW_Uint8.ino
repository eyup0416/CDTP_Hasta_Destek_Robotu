#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <string.h>

#include "GloveBytes.h"

// Eldivenin Serial Monitor ekranindaki STA MAC adresi farkliysa bu satiri guncelle.
constexpr uint8_t ELDIVEN_MAC[6] = {0x38, 0x3E, 0x51, 0xC2, 0x4E, 0x7C};
constexpr uint32_t LINK_TIMEOUT_MS = 300;
constexpr uint32_t PRINT_INTERVAL_MS = 200;

struct ReceivedPacket {
  uint8_t bytes[PACKET_SIZE];
  uint32_t receivedAtMs;
};

QueueHandle_t packetQueue = nullptr;

void stopSetup(const char *operation, esp_err_t error) {
  Serial.printf("%s: %s\n", operation, esp_err_to_name(error));
  while (true) {
    delay(1000);
  }
}

void onReceive(const esp_now_recv_info_t *info, const uint8_t *bytes, int length) {
  if (info == nullptr || info->src_addr == nullptr || bytes == nullptr ||
      length != PACKET_SIZE || memcmp(info->src_addr, ELDIVEN_MAC, sizeof(ELDIVEN_MAC)) != 0 ||
      !isValidPacket(bytes)) {
    return;
  }

  ReceivedPacket received{};
  memcpy(received.bytes, bytes, sizeof(received.bytes));
  received.receivedAtMs = millis();
  xQueueOverwrite(packetQueue, &received);
}

void setup() {
  Serial.begin(115200);
  delay(400);

  if (!WiFi.mode(WIFI_STA)) stopSetup("Wi-Fi STA", ESP_FAIL);

  esp_err_t result = esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
  if (result != ESP_OK) stopSetup("Wi-Fi kanal", result);

  uint8_t ownMac[6]{};
  result = esp_wifi_get_mac(WIFI_IF_STA, ownMac);
  if (result != ESP_OK) stopSetup("Robot MAC", result);
  Serial.printf("Robot STA MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                ownMac[0], ownMac[1], ownMac[2], ownMac[3], ownMac[4], ownMac[5]);

  packetQueue = xQueueCreate(1, sizeof(ReceivedPacket));
  if (packetQueue == nullptr) stopSetup("Alim kuyrugu", ESP_FAIL);

  result = esp_now_init();
  if (result != ESP_OK) stopSetup("ESP-NOW", result);

  result = esp_now_register_recv_cb(onReceive);
  if (result != ESP_OK) stopSetup("ESP-NOW alim", result);

  Serial.printf("ESP-NOW kanal %u | Eldivenden 3 baytlik paket bekleniyor.\n", ESPNOW_CHANNEL);
}

void loop() {
  static bool linkActive = false;
  static bool lastImuValid = false;
  static Command lastCommand = Command::Stop;
  static uint32_t lastReceiveMs = 0;
  static uint32_t lastPrintMs = 0;

  ReceivedPacket received{};
  const bool hasPacket = xQueueReceive(packetQueue, &received, 0) == pdTRUE;
  const uint32_t now = millis();
  if (hasPacket && now - received.receivedAtMs < LINK_TIMEOUT_MS) {
    const bool newLink = !linkActive;
    linkActive = true;
    lastReceiveMs = received.receivedAtMs;

    const uint8_t *bytes = received.bytes;
    const bool imuValid = hasValidTilt(bytes);
    const Command command = imuValid ? static_cast<Command>(bytes[0]) : Command::Stop;
    if (newLink || command != lastCommand || imuValid != lastImuValid ||
        now - lastPrintMs >= PRINT_INTERVAL_MS) {
      lastCommand = command;
      lastImuValid = imuValid;
      lastPrintMs = now;
      if (imuValid) {
        const int x = static_cast<int>(bytes[1]) - ANGLE_OFFSET;
        const int y = static_cast<int>(bytes[2]) - ANGLE_OFFSET;
        Serial.printf("uint8_t [%u, %u, %u] | X=%+d Y=%+d deg | KOMUT: %s\n",
                      bytes[0], bytes[1], bytes[2], x, y, commandText(command));
      } else {
        Serial.printf("uint8_t [%u, %u, %u] | IMU verisi gecersiz | KOMUT: DUR\n",
                      bytes[0], bytes[1], bytes[2]);
      }
    }
  } else if (linkActive && now - lastReceiveMs >= LINK_TIMEOUT_MS) {
    linkActive = false;
    Serial.println("BAGLANTI KESILDI | KOMUT: DUR");
  }
  delay(1);
}
