// Kablosuz güncelleme (OTA): yeni yazılım Bluetooth seri porttan (ya da USB'den) gönderilir.
// Bilgisayar tarafı: robot/guncelle/robot_guncelle.bat (PowerShell, ek program gerekmez).
//
// Protokol (satırlar \n ile biter):
//   PC    -> robot : "guncelle <boyut> <md5>"      (robot dengede değilken kabul edilir)
//   robot -> PC    : "OTA HAZIR <blok>"            (PC en fazla <blok> bayt gönderir, sonra bekler)
//   PC    -> robot : <blok> bayt ikili veri
//   robot -> PC    : "OTA OK <toplam>"             (her bloktan sonra; PC sıradaki bloğu gönderir)
//   ...
//   robot -> PC    : "OTA BITTI"  ve yeniden başlar   ya da   "OTA HATA <sebep>" (eski yazılım kalır)
//
// Güvenlik: MD5 tutmazsa ya da bağlantı koparsa yeni yazılım etkin olmaz, robot eski yazılımla devam eder.
// Gerekli bölümleme: Arduino IDE -> Tools -> Partition Scheme -> "Minimal SPIFFS (1.9MB APP with OTA)".
#pragma once
#include <Arduino.h>

constexpr size_t OTA_BLOK = 480;  // BluetoothSerial alma kuyruğu 512 bayt: blok ona sığmalı

// Güncellemeyi verilen kanal üzerinden yürütür. Başarılıysa robotu yeniden başlatır (geri dönmez).
// Başarısızsa false döner; robot eski yazılımla çalışmaya devam eder.
bool otaCalistir(Stream& kanal, uint32_t boyut, const char* md5);
