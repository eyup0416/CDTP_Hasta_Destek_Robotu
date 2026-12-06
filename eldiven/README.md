# Eldiven yazılımı – ESP32

| Klasör | Ne var |
|---|---|
| `Eldiven_v2/` | **Kullanılan eldiven kodu.** Robota yüklenen kodla birlikte çalışır. |
| `ornek_espnow/Eldiven_ESP_NOW_Uint8/` | Eldiven ekibinin ilk ESP-NOW kodu (20 Hz, 25°/15° eşik). Arşiv. |
| `ornek_espnow/Robot_ESP_NOW_Uint8/` | Haberleşmeyi denemek için yazılmış basit robot alıcısı. Robotun gerçek kodu değil, arşiv. |

## Donanım
- ESP32 + MPU6050 (I²C: SDA 21, SCL 22), düğme GPIO27 (GND'ye), pil.
- Eldiven MAC: `38:3E:51:C2:4E:7C` · Robot MAC: `8C:94:DF:90:50:84` · ESP-NOW kanal 6.
- Başka bir ESP kullanılırsa: eldivende `ROBOT_MAC` (`Eldiven_v2.ino`), robotta `ELDIVEN_MAC` (`robot/denge_robotu/eldiven.cpp`) güncellenmeli. Her iki ESP de açılışta kendi MAC adresini yazar.

## Yükleme
Arduino IDE → `Eldiven_v2/Eldiven_v2.ino` → Kart: ESP32 Dev Module → Yükle. Seri ekran 115200 baud.

## Kullanım
- Açılışta el **düz ve hareketsiz** olmalı (kalibrasyon).
- Ekranda: `On-Arka: 32 ONE | Sag-Sol: 5 SOLA | KOMUT: ILERI`
- El öne eğik → İLERİ, arkaya → GERİ, sola → SOL, sağa → SAĞ, düz → DUR.
- Komut 22°'yi geçince başlar, 14°'nin altına inince biter (aradaki boşluk titremeyi önler).
- Çapraz eğimde baskın eksen seçilir (en az 1.3 kat büyük olan).
- **Düğme:** kısa bas → DUR (el düze gelene kadar kilitli). 2 sn basılı tut → el düzken yeniden kalibrasyon.
- Seri komutlar: `kalib` (kalibrasyon), `esik 22 14` (eşikleri değiştir, kalıcı kaydedilir).

## Protokol (`GloveBytes.h`)
3 baytlık paket, saniyede 50 kez: `[komut, X+90, Y+90]`
- Komut: 0 DUR, 1 İLERİ, 2 GERİ, 3 SOL, 4 SAĞ
- X/Y: elin eğimi (derece). IMU okunamazsa 255.
- Bu dosya robot (`robot/denge_robotu/GloveBytes.h`) ve eldivende **aynı** olmalı.

## Robot ne yapar
Robot, her yeni komutta şartname Ö2'ye göre tek bir ölçülü hareket yapar: İLERİ/GERİ 0,5 m, SOL/SAĞ 90°, sonra dengede durur. Ayrıntı: `robot/README.md` → "Ölçülü hareket".
