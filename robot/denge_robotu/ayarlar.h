// Seri porttan değiştirilebilen ve ESP32'nin hafızasına (NVS) kaydedilen ayarlar.
#pragma once
#include <Arduino.h>

struct Ayarlar {
  // Açı döngüsü (200 Hz). Çıkış: motor gücü, -1..1
  float kp, ki, kd;
  // Hız döngüsü (50 Hz). Giriş: tur/s, çıkış: hedef eğim (derece)
  float vkp, vki;
  float vff;        // ileri besleme: hedef hız başına doğrudan eğim (derece / (tur/s))
  // Yön döngüsü (50 Hz). Giriş: tekerlek hız farkı (tur/s), çıkış: motor gücü farkı
  float tkp, tki;
  float alfa;       // tümleyici filtre katsayısı
  float ofset;      // robot dengedeyken IMU'nun gösterdiği açı (derece)
  float max_egim;   // hız döngüsünün isteyebileceği en büyük eğim (derece)
  float olu_sol, olu_sag;      // ölü bölge, ileri yön (0..1)
  float olu_sol_g, olu_sag_g;  // ölü bölge, geri yön (0..1)
  float enk_tur;    // tekerleğin bir turunda enkoder sayımı (4x okuma)
  float el_hiz, el_donus;  // eldiven komutlarının hızı (tur/s) ve dönüşü (tekerlek hız farkı, tur/s)
  // Ölçülü hareket (şartname Ö2: ileri/geri ~0,5 m, dönüş ~90°)
  float el_mod;     // 1: her komut ölçülü hareket yapar, 0: el eğik kaldıkça sürekli gider
  float adim_m;     // ileri/geri komutunda gidilecek mesafe (m)
  float donus_der;  // sola/sağa komutunda dönülecek açı (derece)
  float teker_cap;  // tekerlek çapı (m)
  float iz;         // iki tekerleğin temas noktaları arası mesafe (m)
  float yavas_ivme; // hedefe yaklaşırken yavaşlama (tur/s²)
  float imu_eksen;  // 0: IMU'nun X ekseni ileri bakar, 1: Y ekseni ileri bakar
  // Yön işaretleri: +1 ya da -1
  float imu_yon, sol_motor_yon, sag_motor_yon, sol_enk_yon, sag_enk_yon;
};

extern Ayarlar A;

void ayarlarYukle();
void ayarlarKaydet();
void ayarlarVarsayilan();
bool ayarYaz(const char* ad, float deger);
void ayarlariListele(Stream& s);
