// Mobil uygulama ile BLE haberleşmesi.
// CDTP_ARA_PROJE'deki firmware/src/ble_link modülünden uyarlandı. Protokol uygulama.md 3. bölümdeki
// v1 ile birebir aynıdır (UUID'ler, paket boyları, alan tipleri), uygulamada değişiklik gerekmez.
// Çok baytlı alanlar little-endian:
//   TELEMETRI   (robot -> telefon, 1 Hz, 12 bayt):
//     u8 surum, u8 sira, u8 pil_yuzde, u8 bayraklar (bit0 sarjda, bit1 motor acik, bit2 hata),
//     i16 egim (derece x 100, IMU'dan), u16 pil_mv, u32 robot_ms
//   KOMUT       (telefon -> robot, 1 bayt): u8 komut. Kodlar GloveBytes.h ile aynı (0 DUR .. 4 SAG)
//   KOMUT_OLAYI (robot -> telefon, komut işlendiği an, 10 bayt):
//     u8 komut_sira, u8 komut, u8 kaynak, u8 sonuc, u16 eldiven_gecikme_ms, u32 robot_ms
// Protokolü değiştirirsen uygulamadaki lib/protocol/robot_protocol.dart ve uygulama.md de değişmeli.
//
// Bluetooth seri port (iletisim.h) Bluedroid kullandığı için burada da Bluedroid BLE kütüphanesi
// (ESP32 çekirdeğiyle gelir) kullanıldı. ARA_PROJE'deki NimBLE, Bluetooth seri portla birlikte çalışmaz.
#pragma once
#include <Arduino.h>

constexpr uint8_t PROTOKOL_SURUMU = 1;

// Komut olayının kaynağı
constexpr uint8_t KAYNAK_TELEFON = 0;
constexpr uint8_t KAYNAK_ELDIVEN = 1;

// Komut olayının sonucu
constexpr uint8_t SONUC_UYGULANDI = 0;
constexpr uint8_t SONUC_GECERSIZ = 1;    // tablo dışı kod
constexpr uint8_t SONUC_REDDEDILDI = 2;  // eldiven açık, robot dengede değil vb.

constexpr uint16_t GECIKME_BILINMIYOR = 0xFFFF;

bool telefonBaslat(const char* ad);  // BLE sunucusu + reklam (uygulama bu adı ve servis UUID'sini arar)

// Son telemetri değerleri. Gönderimi telefonGuncelle() 1 Hz'de yapar.
void telefonTelemetri(uint8_t pilYuzde, bool sarjda, int16_t egimCderece, uint16_t pilMv, bool motorAcik,
                      bool hata);

// Telefondan geçerli bir komut gelince çağrılacak fonksiyon. BLE görevinde değil, telefonGuncelle()
// içinden (ana döngüde) çağrılır: motor ve hareket koduna doğrudan erişmek güvenlidir.
// Bağlantı koparsa ve telefonun son uygulanan komutu hareketse bu fonksiyon DUR ile çağrılır.
void telefonKomutFonksiyonu(void (*fn)(uint8_t komut));

// Robot bir komutu işleme aldığında (telefon ya da eldiven) çağrılır. Telefon bağlıysa hemen bildirilir.
void telefonKomutOlayi(uint8_t komut, uint8_t kaynak, uint8_t sonuc,
                       uint16_t eldivenGecikmeMs = GECIKME_BILINMIYOR);

bool telefonBagli();
void telefonGuncelle();         // ana döngüden sık çağrılır, bloklamaz: komut kuyruğu ve 1 Hz telemetri
void telefonDurum(Stream& s);   // bağlantı, son komut, sayaçlar
