#pragma once

#include <math.h>
#include <stdint.h>

enum class Command : uint8_t {
  Stop = 0,
  Forward = 1,
  Backward = 2,
  Left = 3,
  Right = 4
};

constexpr uint8_t ANGLE_OFFSET = 90;
constexpr uint8_t INVALID_ANGLE = 255;
constexpr uint8_t PACKET_SIZE = 3;
constexpr uint8_t ESPNOW_CHANNEL = 6;

inline bool hasValidTilt(const uint8_t *bytes) {
  return bytes[1] <= 2 * ANGLE_OFFSET && bytes[2] <= 2 * ANGLE_OFFSET;
}

inline bool isValidPacket(const uint8_t *bytes) {
  if (bytes[0] > static_cast<uint8_t>(Command::Right)) return false;
  return hasValidTilt(bytes) ||
         (bytes[0] == static_cast<uint8_t>(Command::Stop) &&
          bytes[1] == INVALID_ANGLE && bytes[2] == INVALID_ANGLE);
}

// Bayt 0: komut. Bayt 1 ve 2: derece cinsinden egim + 90.
// 255, o eksende gecerli olcum olmadigini gosterir.
inline uint8_t encodeTilt(float degrees) {
  if (degrees < -90.0f) degrees = -90.0f;
  if (degrees > 90.0f) degrees = 90.0f;
  return static_cast<uint8_t>(lroundf(degrees) + ANGLE_OFFSET);
}

inline const char *commandText(Command command) {
  switch (command) {
    case Command::Stop: return "DUR";
    case Command::Forward: return "ILERI";
    case Command::Backward: return "GERI";
    case Command::Left: return "SOL";
    case Command::Right: return "SAG";
    default: return "?";
  }
}
