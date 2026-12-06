// Eldivenden ESP-NOW ile gelen komutlar.
// Protokol GloveBytes.h'de (eldiven koduyla aynı dosya, değiştirme):
//   bayt 0: komut (0 DUR, 1 ILERI, 2 GERI, 3 SOL, 4 SAG)
//   bayt 1, 2: el eğimi X, Y (derece + 90; 255 = geçersiz)
#pragma once
#include <Arduino.h>
#include "GloveBytes.h"

bool eldivenBaslat();                   // Wi-Fi STA + ESP-NOW, kanal ESPNOW_CHANNEL
bool eldivenAktif(uint32_t zamanAsimiMs);  // son geçerli paket bu süreden yeni mi
Command eldivenKomut();                 // son paketin komutu (IMU geçersizse DUR)
bool eldivenEgim(int& x, int& y);       // el eğimi (derece); geçersizse false
void eldivenDurum(Stream& s);           // MAC adresleri, son paket, yaşı
