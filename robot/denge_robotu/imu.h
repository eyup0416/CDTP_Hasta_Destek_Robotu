// MPU6050: kütüphane yok, doğrudan register okunur.
#pragma once
#include <Arduino.h>

bool imuBaslat();                         // false: IMU cevap vermedi
uint8_t imuKimlik();                      // WHO_AM_I (0x68 beklenir; klonlarda 0x70/0x72/0x98 olabilir)
bool imuOku(float& ivmeAci, float& hiz);  // eğim (derece, ivmeölçerden) ve eğim hızı (derece/s, gyro)
bool imuGyroKalibre(int ornek);           // false: robot kıpırdadı, sonuç güvenilmez
float imuGyroBias();
// Gyro sapmasını NVS'e kaydet / oradan yükle (açılış kalibrasyonu başarısız olursa yedek)
void imuBiasKaydet();
bool imuBiasYukle();
// Robot dengede değilken her IMU okumasından sonra çağrılır (200 Hz). Robot 1 saniye boyunca
// gerçekten kıpırdamadıysa (gyro titreşimi küçük ve ivme açısı sabit) sapmayı o saniyenin ortalamasıyla
// günceller. Açılışta robot hareket ederken yapılan kötü kalibrasyonu kendiliğinden düzeltir.
// Dönüş: sapma bu çağrıda güncellendiyse true; eski ve yeni değer (derece/s, ileri eksen) yazılır.
bool imuBiasTakip(float& eski, float& yeni);
void imuSonHam(int16_t out[7]);           // ax, ay, az, sıcaklık, gx, gy, gz
void i2cTara(Stream& s);
