#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <math.h>
#include <string.h>

#include "GloveBytes.h"

// Robotun Serial Monitor ekranindaki STA MAC adresi farkliysa bu satiri guncelle.
constexpr uint8_t ROBOT_MAC[6] = {0x8C, 0x94, 0xDF, 0x90, 0x50, 0x84};
bool radioReady = false;

constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;
constexpr int BUTTON_PIN = 27;
constexpr uint8_t MPU_ADDRESSES[] = {0x68, 0x69};

constexpr float DIRECTION_THRESHOLD_DEG = 25.0f;
constexpr float NEUTRAL_THRESHOLD_DEG = 15.0f;
constexpr uint32_t DIRECTION_HOLD_MS = 250;
constexpr uint32_t NEUTRAL_HOLD_MS = 300;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 40;
constexpr uint32_t LOOP_PERIOD_MS = 50;

bool imuCalibrated = false;
uint8_t imuAddress = 0;
bool commandLocked = false;
bool lastButtonReading = HIGH;
bool stableButton = HIGH;
uint32_t lastButtonChange = 0;
uint32_t gestureSince = 0;
uint32_t neutralSince = 0;

float neutralX = 0.0f;
float neutralY = 0.0f;
Command activeCommand = Command::Stop;
Command pendingCommand = Command::Stop;

enum class ImuReadStatus : uint8_t { Ok, I2cError, ZeroSample };

ImuReadStatus readImu(float &tiltX, float &tiltY);
void reportImuReadError(ImuReadStatus status);

ImuReadStatus readImu(float &tiltX, float &tiltY) {
  Wire.beginTransmission(imuAddress);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(imuAddress, size_t{6}) != 6) {
    return ImuReadStatus::I2cError;
  }

  uint8_t bytes[6];
  for (auto &byte : bytes) {
    byte = static_cast<uint8_t>(Wire.read());
  }
  const float x = static_cast<int16_t>((bytes[0] << 8) | bytes[1]);
  const float y = static_cast<int16_t>((bytes[2] << 8) | bytes[3]);
  const float z = static_cast<int16_t>((bytes[4] << 8) | bytes[5]);
  if (x == 0.0f && y == 0.0f && z == 0.0f) {
    return ImuReadStatus::ZeroSample;
  }

  tiltX = atan2f(x, sqrtf(y * y + z * z)) * 180.0f / PI;
  tiltY = atan2f(y, sqrtf(x * x + z * z)) * 180.0f / PI;
  return ImuReadStatus::Ok;
}

void reportImuReadError(ImuReadStatus status) {
  if (status == ImuReadStatus::ZeroSample) {
    Serial.println("IMU: X/Y/Z ivme ornekleri sifir geliyor.");
  } else if (status == ImuReadStatus::I2cError) {
    Serial.println("IMU: I2C okumasinda beklenen 6 bayt alinamadi.");
  }
}

bool calibrateImu() {
  Serial.printf("I2C: SDA=GPIO%d SCL=GPIO%d\n", SDA_PIN, SCL_PIN);
  if (!Wire.begin(SDA_PIN, SCL_PIN, 100000)) {
    Serial.println("IMU: I2C veri yolu baslatilamadi.");
    return false;
  }

  for (const uint8_t address : MPU_ADDRESSES) {
    Wire.beginTransmission(address);
    const uint8_t result = Wire.endTransmission();
    if (result == 0) {
      imuAddress = address;
      Serial.printf("IMU: I2C adresi 0x%02X yanit verdi.\n", address);
      break;
    }
    Serial.printf("IMU: 0x%02X yanit yok (Wire hata kodu %u).\n", address, result);
  }
  if (imuAddress == 0) {
    Serial.println("IMU: 0x68 ve 0x69 adreslerine erisilemedi. SDA, SCL, VCC ve GND'yi kontrol et.");
    return false;
  }

  Wire.beginTransmission(imuAddress);
  Wire.write(0x6B);
  Wire.write(0x00);
  const uint8_t wakeResult = Wire.endTransmission();
  if (wakeResult != 0) {
    Serial.printf("IMU: Uyandirma yazimi basarisiz (Wire hata kodu %u).\n", wakeResult);
    return false;
  }
  delay(500);

  Serial.println("KALIBRASYON: Eldiveni duz ve sabit tut.");
  delay(3000);

  constexpr int sampleCount = 150;
  constexpr int maxAttempts = 190;
  int validSamples = 0;
  ImuReadStatus lastFailure = ImuReadStatus::Ok;
  float sumX = 0.0f;
  float sumY = 0.0f;
  for (int i = 0; i < maxAttempts && validSamples < sampleCount; ++i) {
    float x, y;
    const ImuReadStatus status = readImu(x, y);
    if (status == ImuReadStatus::Ok) {
      sumX += x;
      sumY += y;
      ++validSamples;
    } else {
      lastFailure = status;
    }
    delay(20);
  }
  if (validSamples < sampleCount) {
    reportImuReadError(lastFailure);
    Serial.printf("IMU: Kalibrasyon icin %d/%d gecerli ornek alindi.\n", validSamples, sampleCount);
    return false;
  }
  neutralX = sumX / validSamples;
  neutralY = sumY / validSamples;
  Serial.println("SISTEM HAZIR");
  return true;
}

void setCommand(Command command, bool forcePrint) {
  if (activeCommand != command || forcePrint) {
    activeCommand = command;
    Serial.printf("KOMUT: %s\n", commandText(command));
  }
}

void updateButton(uint32_t now) {
  const bool reading = digitalRead(BUTTON_PIN);
  if (reading != lastButtonReading) {
    lastButtonReading = reading;
    lastButtonChange = now;
  }
  if (reading != stableButton && now - lastButtonChange >= BUTTON_DEBOUNCE_MS) {
    stableButton = reading;
    if (stableButton == LOW) {
      setCommand(Command::Stop, true);
      commandLocked = true;
      pendingCommand = Command::Stop;
      neutralSince = 0;
    }
  }
}

Command detectDirection(float x, float y) {
  if (y <= -DIRECTION_THRESHOLD_DEG) return Command::Forward;
  if (y >= DIRECTION_THRESHOLD_DEG) return Command::Backward;
  if (x >= DIRECTION_THRESHOLD_DEG) return Command::Left;
  if (x <= -DIRECTION_THRESHOLD_DEG) return Command::Right;
  return Command::Stop;
}

void updateGesture(float x, float y, bool imuValid, uint32_t now) {
  if (!imuValid || stableButton == LOW) {
    setCommand(Command::Stop, false);
    commandLocked = true;
    pendingCommand = Command::Stop;
    neutralSince = 0;
    return;
  }

  const Command direction = detectDirection(x, y);
  if (commandLocked) {
    if (direction != activeCommand) {
      setCommand(Command::Stop, false);
    }

    const bool neutral = fabsf(x) < NEUTRAL_THRESHOLD_DEG && fabsf(y) < NEUTRAL_THRESHOLD_DEG;
    if (!neutral) {
      neutralSince = 0;
    } else if (neutralSince == 0) {
      neutralSince = now;
    } else if (now - neutralSince >= NEUTRAL_HOLD_MS) {
      commandLocked = false;
      neutralSince = 0;
      Serial.println("NOTR: HAZIR");
    }
    return;
  }

  if (direction == Command::Stop || direction != pendingCommand) {
    pendingCommand = direction;
    gestureSince = now;
    return;
  }
  if (now - gestureSince >= DIRECTION_HOLD_MS) {
    setCommand(direction, false);
    commandLocked = true;
    pendingCommand = Command::Stop;
  }
}

uint8_t packet[PACKET_SIZE] = {
  static_cast<uint8_t>(Command::Stop), INVALID_ANGLE, INVALID_ANGLE
};

bool startEspNow() {
  if (!WiFi.mode(WIFI_STA)) {
    Serial.println("Wi-Fi STA baslatilamadi.");
    return false;
  }

  uint8_t ownMac[6]{};
  esp_err_t result = esp_wifi_get_mac(WIFI_IF_STA, ownMac);
  if (result == ESP_OK) {
    Serial.printf("Eldiven STA MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  ownMac[0], ownMac[1], ownMac[2], ownMac[3], ownMac[4], ownMac[5]);
    result = esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
  }
  if (result == ESP_OK) result = esp_now_init();
  if (result == ESP_OK) {
    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, ROBOT_MAC, sizeof(ROBOT_MAC));
    peer.channel = ESPNOW_CHANNEL;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;
    result = esp_now_add_peer(&peer);
  }
  if (result != ESP_OK) {
    Serial.printf("ESP-NOW baslatma hatasi: %s\n", esp_err_to_name(result));
    return false;
  }

  Serial.printf("ESP-NOW kanal %u, hedef %02X:%02X:%02X:%02X:%02X:%02X\n",
                ESPNOW_CHANNEL, ROBOT_MAC[0], ROBOT_MAC[1], ROBOT_MAC[2],
                ROBOT_MAC[3], ROBOT_MAC[4], ROBOT_MAC[5]);
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(400);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  radioReady = startEspNow();
  imuCalibrated = calibrateImu();
  if (!imuCalibrated) {
    Serial.println("IMU kalibrasyonu basarisiz. Baglantiyi duzelt ve resetle.");
  }
}

void loop() {
  static uint32_t lastSampleMs = 0;
  static uint32_t lastPrintMs = 0;
  static uint32_t lastSendErrorMs = 0;
  static ImuReadStatus lastReadStatus = ImuReadStatus::Ok;
  const uint32_t sampleStart = millis();

  if (sampleStart - lastSampleMs >= LOOP_PERIOD_MS) {
    lastSampleMs = sampleStart;
    float x = 0.0f;
    float y = 0.0f;
    const ImuReadStatus status = imuCalibrated ? readImu(x, y) : ImuReadStatus::I2cError;
    const bool imuValid = status == ImuReadStatus::Ok;
    if (imuCalibrated && status != lastReadStatus) {
      if (imuValid) {
        Serial.println("IMU: Olcum geri geldi.");
      } else {
        reportImuReadError(status);
      }
      lastReadStatus = status;
    }
    if (imuValid) {
      x -= neutralX;
      y -= neutralY;
    }

    const uint32_t now = millis();
    updateButton(now);
    updateGesture(x, y, imuValid, now);
    packet[0] = static_cast<uint8_t>(activeCommand);
    packet[1] = imuValid ? encodeTilt(x) : INVALID_ANGLE;
    packet[2] = imuValid ? encodeTilt(y) : INVALID_ANGLE;

    if (radioReady) {
      const esp_err_t result = esp_now_send(ROBOT_MAC, packet, sizeof(packet));
      if (result != ESP_OK && now - lastSendErrorMs >= 1000) {
        lastSendErrorMs = now;
        Serial.printf("ESP-NOW gonderim hatasi: %s\n", esp_err_to_name(result));
      }
    }

    if (imuValid && now - lastPrintMs >= 500) {
      lastPrintMs = now;
      Serial.printf("uint8_t [%u, %u, %u] | %s\n", packet[0], packet[1], packet[2], commandText(activeCommand));
    }
  }

  delay(1);
}
