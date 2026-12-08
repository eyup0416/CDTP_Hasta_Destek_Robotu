#include "imu.h"
#include "config.h"
#include "ayarlar.h"
#include <Wire.h>
#include <Preferences.h>

static const uint8_t ADR = 0x68;           // AD0 boş -> 0x68
static const float GYRO_OLCEK = 65.5f;     // ±500 °/s
static float gyroBiasX = 0.0f, gyroBiasY = 0.0f;  // derece/s, ham eksende
static int16_t ham[7];

static bool yaz(uint8_t reg, uint8_t deger) {
  Wire.beginTransmission(ADR);
  Wire.write(reg);
  Wire.write(deger);
  return Wire.endTransmission() == 0;
}

static bool oku(uint8_t reg, uint8_t* buf, int n) {
  Wire.beginTransmission(ADR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)ADR, n) != n) return false;
  for (int i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

uint8_t imuKimlik() {
  uint8_t k = 0;
  if (!oku(0x75, &k, 1)) return 0;
  return k;
}

bool imuBaslat() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  delay(20);
  if (!yaz(0x6B, 0x80)) return false;  // reset
  delay(100);
  bool ok = yaz(0x6B, 0x01);           // uyan, saat: gyro X PLL
  ok &= yaz(0x19, 4);                  // örnekleme: 1 kHz / (1+4) = 200 Hz
  ok &= yaz(0x1A, 3);                  // alçak geçiren filtre ~44 Hz
  ok &= yaz(0x1B, 0x08);               // gyro ±500 °/s
  ok &= yaz(0x1C, 0x08);               // ivme ±4 g
  delay(50);
  return ok && imuKimlik() != 0;
}

static bool hamOku() {
  uint8_t b[14];
  if (!oku(0x3B, b, 14)) return false;
  for (int i = 0; i < 7; i++) ham[i] = (int16_t)((b[2 * i] << 8) | b[2 * i + 1]);
  return true;
}

// Z yukarı. Öne doğru bakan eksen ayarla seçilir (imu_eksen):
//  0: X ileri. Öne eğilince ax = -g·sinθ -> θ = atan2(-ax, az), eğim hızı = +gy
//  1: Y ileri. Öne eğilince ay = -g·sinθ -> θ = atan2(-ay, az), eğim hızı = -gx
// Kart 180° ters takıldıysa imu_yon = -1 açıyı ve hızı birlikte çevirir.
static bool yEkseni() { return A.imu_eksen > 0.5f; }

bool imuOku(float& ivmeAci, float& hiz) {
  if (!hamOku()) return false;
  float ax = ham[0], ay = ham[1], az = ham[2], gx = ham[4], gy = ham[5];
  if (yEkseni()) {
    ivmeAci = A.imu_yon * atan2f(-ay, az) * RAD_TO_DEG;
    hiz = A.imu_yon * -(gx / GYRO_OLCEK - gyroBiasX);
  } else {
    ivmeAci = A.imu_yon * atan2f(-ax, az) * RAD_TO_DEG;
    hiz = A.imu_yon * (gy / GYRO_OLCEK - gyroBiasY);
  }
  return true;
}

bool imuGyroKalibre(int ornek) {
  double tx = 0, ty = 0, kare = 0;
  int n = 0;
  for (int i = 0; i < ornek; i++) {
    if (hamOku()) {
      float gx = ham[4] / GYRO_OLCEK, gy = ham[5] / GYRO_OLCEK;
      float g = yEkseni() ? gx : gy;
      tx += gx;
      ty += gy;
      kare += (double)g * g;
      n++;
    }
    delay(3);
  }
  if (n < ornek / 2) return false;
  gyroBiasX = tx / n;
  gyroBiasY = ty / n;
  float ort = yEkseni() ? gyroBiasX : gyroBiasY;
  float sapma = sqrt(fmax(0.0, kare / n - (double)ort * ort));
  return sapma < 1.5f;  // °/s; üstü = kalibrasyon sırasında hareket vardı
}

float imuGyroBias() { return yEkseni() ? gyroBiasX : gyroBiasY; }

void imuBiasKaydet() {
  Preferences p;
  if (!p.begin("imu", false)) return;
  p.putFloat("bias_x", gyroBiasX);
  p.putFloat("bias_y", gyroBiasY);
  p.end();
}

bool imuBiasYukle() {
  Preferences p;
  if (!p.begin("imu", true)) return false;
  bool var = p.isKey("bias_x") && p.isKey("bias_y");
  if (var) {
    gyroBiasX = p.getFloat("bias_x", 0.0f);
    gyroBiasY = p.getFloat("bias_y", 0.0f);
  }
  p.end();
  return var;
}

// 1 saniyelik pencere (200 okuma). Durgunluk ölçütleri:
//   ileri eksendeki gyro titreşimi (std) < TAKIP_STD derece/s
//   ivmeölçer açısının pencere içindeki değişimi < TAKIP_ACI derece (yavaş ve düzgün dönüşü de yakalar)
static const int TAKIP_PENCERE = 200;
static const float TAKIP_STD = 0.6f;
static const float TAKIP_ACI = 0.6f;
static double tkX = 0, tkY = 0, tkKare = 0;
static float tkAciMin = 1e9f, tkAciMax = -1e9f;
static int tkN = 0;

bool imuBiasTakip(float& eski, float& yeni) {
  float gx = ham[4] / GYRO_OLCEK, gy = ham[5] / GYRO_OLCEK;
  float g = yEkseni() ? gx : gy;
  float aci = (yEkseni() ? atan2f(-(float)ham[1], ham[2]) : atan2f(-(float)ham[0], ham[2])) * RAD_TO_DEG;
  tkX += gx;
  tkY += gy;
  tkKare += (double)g * g;
  tkAciMin = fminf(tkAciMin, aci);
  tkAciMax = fmaxf(tkAciMax, aci);
  if (++tkN < TAKIP_PENCERE) return false;
  float ortX = tkX / tkN, ortY = tkY / tkN;
  float ort = yEkseni() ? ortX : ortY;
  float std = sqrt(fmax(0.0, tkKare / tkN - (double)ort * ort));
  bool durgun = std < TAKIP_STD && (tkAciMax - tkAciMin) < TAKIP_ACI;
  tkX = tkY = tkKare = 0;
  tkAciMin = 1e9f;
  tkAciMax = -1e9f;
  tkN = 0;
  if (!durgun) return false;
  eski = imuGyroBias();
  gyroBiasX = ortX;
  gyroBiasY = ortY;
  yeni = imuGyroBias();
  return true;
}

void imuSonHam(int16_t out[7]) {
  for (int i = 0; i < 7; i++) out[i] = ham[i];
}

void i2cTara(Stream& s) {
  int bulunan = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      s.printf("  0x%02X bulundu%s\n", a, a == 0x68 ? " (MPU6050)" : "");
      bulunan++;
    }
  }
  if (!bulunan) s.println(F("  Hicbir cihaz yok. SDA=D21, SCL=D22, VCC=3.3V, GND kablolarini kontrol et."));
}
