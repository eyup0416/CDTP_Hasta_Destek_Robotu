// ÇDTP Denge Robotu - Eldiven (sürüm 2)
// Elin eğimini ölçer, ESP-NOW ile robota 3 baytlık paket yollar.
// Protokol (GloveBytes.h) ilk sürümle aynı: robot tarafında değişiklik gerekmez.
//
// İlk sürüme göre farklar:
//   - 50 Hz ölçüm ve gönderim (eskisi 20 Hz)
//   - Hafif filtre: el titremesi komutları zıplatmaz
//   - Başlama eşiği 22°, bitme eşiği 14° (histerezis): sınırda gidip gelmez
//     Seri porttan değiştirilebilir: "esik 25 15" (kalıcı kaydedilir), "kalib" ile kalibrasyon
//   - Komut 50 ms tutulunca başlar (eskisi 250 ms)
//   - Bir yönden diğerine doğrudan geçilir; elin önce düz konuma dönmesi gerekmez
//   - Çapraz eğimde baskın eksen seçilir (ör. öne 30°, sola 12° → İLERİ)
//   - Ekranda anlaşılır açı: "On-Arka: 32 ONE | Sag-Sol: 5 SOLA | KOMUT: ILERI"
//   - Düğmeye kısa bas: DUR (el düz konuma gelene kadar kilitli)
//     Düğmeyi 2 sn basılı tut: el düzken yeniden kalibrasyon

#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <math.h>
#include <Preferences.h>

#include "GloveBytes.h"

// ---------------- Ayarlar ----------------
// Robotun MAC adresi (robot "durum" komutunda yazar)
constexpr uint8_t ROBOT_MAC[6] = {0x8C, 0x94, 0xDF, 0x90, 0x50, 0x84};

constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;
constexpr int BUTTON_PIN = 27;

// Eşikler seri porttan değiştirilebilir ve kalıcı kaydedilir: "esik 22 14"
float BASLA_ESIGI_DERECE = 22.0f;  // bu eğimi geçince komut başlar (nötr alanın sınırı)
float BITIS_ESIGI_DERECE = 14.0f;  // bunun altına inince komut biter
constexpr float BASKINLIK_ORANI = 1.3f;      // çapraz eğimde baskın eksen en az bu kadar büyük olmalı
constexpr uint32_t KOMUT_TUTMA_MS = 50;      // yeni komut bu kadar süre tutulunca geçerli olur
constexpr float FILTRE = 0.5f;               // 0..1, büyüdükçe hızlı ama titrek
constexpr uint32_t DONGU_MS = 20;            // 50 Hz
constexpr uint32_t YAZDIRMA_MS = 150;        // ekrana yazma aralığı
constexpr uint32_t KALIBRASYON_BASILI_MS = 2000;

// ---------------- Durum ----------------
uint8_t imuAdres = 0;
bool imuHazir = false;
bool radyoHazir = false;
float notrX = 0, notrY = 0;   // kalibrasyondaki duruş
float filtX = 0, filtY = 0;   // filtreli eğim (nötre göre), derece
Command aktif = Command::Stop;
Command aday = Command::Stop;
uint32_t adayBaslangic = 0;
bool kilitli = false;          // düğmeden sonra el düz konuma gelene kadar DUR
uint32_t hataSayisi = 0;

uint8_t paket[PACKET_SIZE] = {static_cast<uint8_t>(Command::Stop), INVALID_ANGLE, INVALID_ANGLE};

// ---------------- IMU ----------------
bool imuYaz(uint8_t reg, uint8_t deger) {
  Wire.beginTransmission(imuAdres);
  Wire.write(reg);
  Wire.write(deger);
  return Wire.endTransmission() == 0;
}

// Ham ivmeden eğim: X = sağ-sol, Y = ön-arka (ilk sürümle aynı eksenler ve işaretler)
bool imuOku(float& x, float& y) {
  Wire.beginTransmission(imuAdres);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)imuAdres, 6) != 6) return false;
  uint8_t b[6];
  for (auto& v : b) v = Wire.read();
  float ax = (int16_t)((b[0] << 8) | b[1]);
  float ay = (int16_t)((b[2] << 8) | b[3]);
  float az = (int16_t)((b[4] << 8) | b[5]);
  if (ax == 0 && ay == 0 && az == 0) return false;
  x = atan2f(ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG;
  y = atan2f(ay, sqrtf(ax * ax + az * az)) * RAD_TO_DEG;
  return true;
}

bool imuBaslat() {
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  const uint8_t adresler[] = {0x68, 0x69};
  for (uint8_t a : adresler) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { imuAdres = a; break; }
  }
  if (!imuAdres) {
    Serial.println("IMU BULUNAMADI (0x68/0x69). SDA=21, SCL=22, VCC=3V3, GND kablolarini kontrol et.");
    return false;
  }
  bool ok = imuYaz(0x6B, 0x00);   // uyan
  ok &= imuYaz(0x1A, 0x03);       // dahili filtre ~44 Hz
  ok &= imuYaz(0x1C, 0x00);       // ivme ±2 g
  delay(50);
  Serial.printf("IMU 0x%02X adresinde bulundu.\n", imuAdres);
  return ok;
}

bool kalibreEt() {
  Serial.println("KALIBRASYON: eli duz ve sabit tut (1 sn)...");
  delay(500);
  float tx = 0, ty = 0;
  int n = 0;
  for (int i = 0; i < 80 && n < 50; i++) {
    float x, y;
    if (imuOku(x, y)) { tx += x; ty += y; n++; }
    delay(10);
  }
  if (n < 50) {
    Serial.println("KALIBRASYON BASARISIZ: IMU okunamadi.");
    return false;
  }
  notrX = tx / n;
  notrY = ty / n;
  filtX = filtY = 0;
  Serial.printf("KALIBRASYON TAMAM (notr X=%.1f Y=%.1f). SISTEM HAZIR\n", notrX, notrY);
  return true;
}

// ---------------- Komut ----------------
// Y < 0: öne eğik → ILERI, Y > 0: arkaya → GERI, X > 0: sola → SOL, X < 0: sağa → SAG
Command yonBul(float x, float y, float esik) {
  float ax = fabsf(x), ay = fabsf(y);
  if (ay >= esik && ay >= ax * BASKINLIK_ORANI) return y < 0 ? Command::Forward : Command::Backward;
  if (ax >= esik && ax >= ay * BASKINLIK_ORANI) return x > 0 ? Command::Left : Command::Right;
  if (ay >= esik && ay >= ax) return y < 0 ? Command::Forward : Command::Backward;  // çapraz: büyük olan
  if (ax >= esik) return x > 0 ? Command::Left : Command::Right;
  return Command::Stop;
}

// Aktif komut, kendi ekseni bitiş eşiğinin üstünde kaldığı sürece devam eder.
bool aktifSuruyor(float x, float y) {
  switch (aktif) {
    case Command::Forward: return y <= -BITIS_ESIGI_DERECE;
    case Command::Backward: return y >= BITIS_ESIGI_DERECE;
    case Command::Left: return x >= BITIS_ESIGI_DERECE;
    case Command::Right: return x <= -BITIS_ESIGI_DERECE;
    default: return false;
  }
}

void komutGuncelle(float x, float y, uint32_t simdi) {
  bool notr = fabsf(x) < BITIS_ESIGI_DERECE && fabsf(y) < BITIS_ESIGI_DERECE;
  if (kilitli) {
    aktif = Command::Stop;
    if (notr) kilitli = false;
    return;
  }

  Command yeni = yonBul(x, y, BASLA_ESIGI_DERECE);
  if (yeni == Command::Stop) {
    // Yeni bir yöne geçilmiyor: aktif komut bitiş eşiğine kadar devam
    if (!aktifSuruyor(x, y)) aktif = Command::Stop;
    aday = Command::Stop;
    return;
  }
  if (yeni == aktif) {
    aday = Command::Stop;
    return;
  }
  // Farklı bir yön: eski yön artık geçerli değilse hemen dur, yeni yön kısa süre tutulursa geç
  if (!aktifSuruyor(x, y)) aktif = Command::Stop;
  if (yeni != aday) {
    aday = yeni;
    adayBaslangic = simdi;
  } else if (simdi - adayBaslangic >= KOMUT_TUTMA_MS) {
    aktif = yeni;
    aday = Command::Stop;
  }
}

// ---------------- Düğme ----------------
void dugmeGuncelle(uint32_t simdi) {
  static bool basili = false;
  static uint32_t basmaZamani = 0;
  static bool kalibreYapildi = false;
  bool simdiBasili = digitalRead(BUTTON_PIN) == LOW;
  if (simdiBasili && !basili) {
    basili = true;
    basmaZamani = simdi;
    kalibreYapildi = false;
    aktif = Command::Stop;
    kilitli = true;
    Serial.println("DUGME: DUR");
  } else if (simdiBasili && !kalibreYapildi && simdi - basmaZamani >= KALIBRASYON_BASILI_MS) {
    kalibreYapildi = true;
    imuHazir = kalibreEt();
    kilitli = false;
  } else if (!simdiBasili && basili && simdi - basmaZamani > 40) {
    basili = false;
  }
}

// ---------------- ESP-NOW ----------------
bool radyoBaslat() {
  if (!WiFi.mode(WIFI_STA)) return false;
  uint8_t mac[6]{};
  esp_wifi_get_mac(WIFI_IF_STA, mac);
  Serial.printf("Eldiven MAC: %02X:%02X:%02X:%02X:%02X:%02X\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  if (esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE) != ESP_OK) return false;
  if (esp_now_init() != ESP_OK) return false;
  esp_now_peer_info_t peer{};
  memcpy(peer.peer_addr, ROBOT_MAC, 6);
  peer.channel = ESPNOW_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) return false;
  Serial.printf("ESP-NOW kanal %u -> robot %02X:%02X:%02X:%02X:%02X:%02X\n", ESPNOW_CHANNEL, ROBOT_MAC[0],
                ROBOT_MAC[1], ROBOT_MAC[2], ROBOT_MAC[3], ROBOT_MAC[4], ROBOT_MAC[5]);
  return true;
}

// ---------------- Ekran ----------------
void yazdir(bool gecerli) {
  if (!gecerli) {
    Serial.println("IMU OKUNAMIYOR | KOMUT: DUR");
    return;
  }
  int onArka = (int)lroundf(fabsf(filtY));
  int sagSol = (int)lroundf(fabsf(filtX));
  const char* oaYon = fabsf(filtY) < 2 ? "    " : (filtY < 0 ? "ONE " : "ARKA");
  const char* ssYon = fabsf(filtX) < 2 ? "    " : (filtX > 0 ? "SOLA" : "SAGA");
  Serial.printf("On-Arka: %2d %s | Sag-Sol: %2d %s | KOMUT: %-5s%s\n", onArka, oaYon, sagSol, ssYon,
                commandText(aktif), kilitli ? " (kilitli: eli duz getir)" : "");
}

// ---------------- Ana döngü ----------------
// ---------------- Kalıcı ayar ----------------
void esikYukle() {
  Preferences p;
  if (!p.begin("eldiven", true)) return;
  BASLA_ESIGI_DERECE = p.getFloat("basla", BASLA_ESIGI_DERECE);
  BITIS_ESIGI_DERECE = p.getFloat("bitis", BITIS_ESIGI_DERECE);
  p.end();
}

void esikKaydet() {
  Preferences p;
  p.begin("eldiven", false);
  p.putFloat("basla", BASLA_ESIGI_DERECE);
  p.putFloat("bitis", BITIS_ESIGI_DERECE);
  p.end();
}

// Seri komutlar: "esik <basla> <bitis>", "kalib", "?"
void seriOku() {
  static char satir[40];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') {
      if (n < sizeof(satir) - 1) satir[n++] = c;
      continue;
    }
    satir[n] = 0;
    n = 0;
    float a, b;
    if (sscanf(satir, "esik %f %f", &a, &b) == 2 && a > b && b >= 3 && a <= 60) {
      BASLA_ESIGI_DERECE = a;
      BITIS_ESIGI_DERECE = b;
      esikKaydet();
      Serial.printf("Esikler kaydedildi: baslama %.0f, bitis %.0f derece\n", a, b);
    } else if (!strcmp(satir, "kalib")) {
      imuHazir = kalibreEt();
    } else if (satir[0]) {
      Serial.printf("Komutlar: 'esik <baslama> <bitis>' (simdi %.0f %.0f), 'kalib'\n", BASLA_ESIGI_DERECE,
                    BITIS_ESIGI_DERECE);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  esikYukle();
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Serial.println("\n=== CDTP Eldiven v2 ===");
  radyoHazir = radyoBaslat();
  if (!radyoHazir) Serial.println("ESP-NOW BASLATILAMADI");
  imuHazir = imuBaslat() && kalibreEt();
  Serial.printf("Esikler: baslama %.0f derece, bitis %.0f derece, tutma %lu ms\n", BASLA_ESIGI_DERECE,
                BITIS_ESIGI_DERECE, (unsigned long)KOMUT_TUTMA_MS);
}

void loop() {
  static uint32_t sonDongu = 0, sonYazdirma = 0;
  static Command sonYazilanKomut = Command::Stop;
  seriOku();
  uint32_t simdi = millis();
  if (simdi - sonDongu < DONGU_MS) return;
  sonDongu = simdi;

  float x = 0, y = 0;
  bool gecerli = imuHazir && imuOku(x, y);
  if (gecerli) {
    x -= notrX;
    y -= notrY;
    filtX += FILTRE * (x - filtX);
    filtY += FILTRE * (y - filtY);
    hataSayisi = 0;
  } else if (imuHazir && ++hataSayisi == 25) {
    Serial.println("IMU 0.5 sn'dir okunamiyor: kablolari kontrol et.");
  }

  dugmeGuncelle(simdi);
  if (gecerli) komutGuncelle(filtX, filtY, simdi);
  else aktif = Command::Stop;

  paket[0] = static_cast<uint8_t>(aktif);
  paket[1] = gecerli ? encodeTilt(filtX) : INVALID_ANGLE;
  paket[2] = gecerli ? encodeTilt(filtY) : INVALID_ANGLE;
  if (radyoHazir) esp_now_send(ROBOT_MAC, paket, PACKET_SIZE);

  if (aktif != sonYazilanKomut || simdi - sonYazdirma >= YAZDIRMA_MS) {
    sonYazilanKomut = aktif;
    sonYazdirma = simdi;
    yazdir(gecerli);
  }
}
