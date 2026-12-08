#include "eldiven.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// Eldivenin MAC adresi (eldiven kodu açılışta "Eldiven STA MAC" olarak yazar).
// Sadece bu adresten gelen paketler kabul edilir.
static const uint8_t ELDIVEN_MAC[6] = {0x38, 0x3E, 0x51, 0xC2, 0x4E, 0x7C};

static portMUX_TYPE kilit = portMUX_INITIALIZER_UNLOCKED;
static uint8_t sonPaket[PACKET_SIZE] = {0, INVALID_ANGLE, INVALID_ANGLE};
static volatile uint32_t sonPaketMs = 0;
static volatile bool paketVar = false;
static volatile uint32_t paketSayisi = 0, reddedilen = 0;
static bool hazir = false;

static void paketAl(const uint8_t* kaynak, const uint8_t* veri, int uzunluk) {
  if (!kaynak || !veri || uzunluk != PACKET_SIZE || memcmp(kaynak, ELDIVEN_MAC, 6) != 0 ||
      !isValidPacket(veri)) {
    reddedilen++;
    return;
  }
  portENTER_CRITICAL(&kilit);
  memcpy(sonPaket, veri, PACKET_SIZE);
  sonPaketMs = millis();
  paketVar = true;
  paketSayisi++;
  portEXIT_CRITICAL(&kilit);
}

// ESP32 Arduino çekirdeği 3.x'te alım fonksiyonunun imzası değişti; ikisi de desteklenir.
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
static void alimCb(const esp_now_recv_info_t* bilgi, const uint8_t* veri, int uzunluk) {
  paketAl(bilgi ? bilgi->src_addr : nullptr, veri, uzunluk);
}
#else
static void alimCb(const uint8_t* mac, const uint8_t* veri, int uzunluk) {
  paketAl(mac, veri, uzunluk);
}
#endif

bool eldivenBaslat() {
  if (!WiFi.mode(WIFI_STA)) return false;
  if (esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE) != ESP_OK) return false;
  if (esp_now_init() != ESP_OK) return false;
  if (esp_now_register_recv_cb(alimCb) != ESP_OK) return false;
  hazir = true;
  return true;
}

bool eldivenAktif(uint32_t zamanAsimiMs) {
  return paketVar && (millis() - sonPaketMs) < zamanAsimiMs;
}

Command eldivenKomut() {
  uint8_t p[PACKET_SIZE];
  portENTER_CRITICAL(&kilit);
  memcpy(p, sonPaket, PACKET_SIZE);
  portEXIT_CRITICAL(&kilit);
  if (!hasValidTilt(p) || p[0] > static_cast<uint8_t>(Command::Right)) return Command::Stop;
  return static_cast<Command>(p[0]);
}

bool eldivenEgim(int& x, int& y) {
  uint8_t p[PACKET_SIZE];
  portENTER_CRITICAL(&kilit);
  memcpy(p, sonPaket, PACKET_SIZE);
  portEXIT_CRITICAL(&kilit);
  if (!hasValidTilt(p)) return false;
  x = (int)p[1] - ANGLE_OFFSET;
  y = (int)p[2] - ANGLE_OFFSET;
  return true;
}

uint32_t eldivenPaketYasi() { return millis() - sonPaketMs; }

void eldivenDurum(Stream& s) {
  uint8_t mac[6] = {0};
  esp_wifi_get_mac(WIFI_IF_STA, mac);
  uint8_t p[PACKET_SIZE];
  portENTER_CRITICAL(&kilit);
  memcpy(p, sonPaket, PACKET_SIZE);
  portEXIT_CRITICAL(&kilit);
  s.printf("ESP-NOW: %s, kanal %u, robot MAC %02X:%02X:%02X:%02X:%02X:%02X\n", hazir ? "acik" : "KAPALI",
           ESPNOW_CHANNEL, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  if (!paketVar) {
    s.printf("Eldiven: hic paket gelmedi (reddedilen: %lu)\n", (unsigned long)reddedilen);
    return;
  }
  char aci[32];
  if (hasValidTilt(p)) snprintf(aci, sizeof(aci), "X=%+d Y=%+d", (int)p[1] - ANGLE_OFFSET, (int)p[2] - ANGLE_OFFSET);
  else snprintf(aci, sizeof(aci), "eldiven IMU gecersiz");
  s.printf("Eldiven: son komut %s, %s, ham [%u %u %u], %lu ms once, toplam %lu paket (reddedilen %lu)\n",
           commandText(eldivenKomut()), aci, p[0], p[1], p[2], (unsigned long)(millis() - sonPaketMs),
           (unsigned long)paketSayisi, (unsigned long)reddedilen);
}
