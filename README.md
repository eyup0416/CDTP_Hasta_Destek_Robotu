# ÇDTP – İki Tekerlekli Ev İçi Hasta Destek Robotu

YTÜ Elektrik-Elektronik Fakültesi · Çok Disiplinli Tasarım Projesi · 2026-27 Güz

Kendi dengesini sağlayan iki tekerlekli robot, eldivenle verilen komutlarla ilaç kutusunu taşır, sonra şarj istasyonuna kendisi yerleşir. Şartname: [`belgeler/CDTP_Teknik_Sartname_v14.pdf`](belgeler/CDTP_Teknik_Sartname_v14.pdf).

## Neyi nerede bulursun

| Klasör | İçerik | Kim için |
|---|---|---|
| [`robot/`](robot/) | **Robot ESP32 kodu** (`robot/denge_robotu/denge_robotu.ino`): denge, hareket, eldiven alıcısı, Bluetooth, testler | Kontrol |
| [`eldiven/`](eldiven/) | **Eldiven ESP32 kodu** (`eldiven/Eldiven_v2/Eldiven_v2.ino`) ve ilk ESP-NOW örnekleri | Biyomedikal, Elektronik |
| [`donanim/`](donanim/) | Pin ve kablo belgesi, devre şeması PDF'i, orta kat 3D haritası, şema scriptleri | Elektrik, Elektronik |
| [`belgeler/`](belgeler/) | Teknik şartname | Herkes |

Her klasörün kendi `README.md` dosyası nasıl yükleneceğini ve kullanılacağını anlatır.

## Hızlı başlangıç

**Robot:** Arduino IDE → `robot/denge_robotu/denge_robotu.ino` → Kart: ESP32 Dev Module, Partition Scheme: **Minimal SPIFFS (with OTA)**, Flash Mode: DOUT → Yükle.
Açılışta robot yatık ve hareketsiz olsun. Dikleştir, mavi LED yanıp sönerken **BOOT tuşunu 0,3 sn basılı tut** → denge başlar.

**Eldiven:** Arduino IDE → `eldiven/Eldiven_v2/Eldiven_v2.ino` → Yükle. Açılışta el düz dursun.
Eli bir kez eğ: öne → robot 0,5 m ileri, arkaya → 0,5 m geri, sola/sağa → yerinde 90° döner. Sonra el düz → DUR.

**İzleme:** Robot Bluetooth'ta **CDTP_Denge** adıyla görünür. Eşleştir, Arduino IDE'de o COM portunu 115200 baud ile aç, `yardim` yaz.

## Sistem

```
Eldiven (ESP32 + MPU6050)  --ESP-NOW, kanal 6, 50 Hz-->  Robot (ESP32)
                                                          ├─ MPU6050 (eğim, 200 Hz)
                                                          ├─ 2 × BTS7960 + JGB37-520 enkoderli motor
                                                          ├─ Bluetooth "CDTP_Denge" (izleme / ayar)
                                                          └─ 3S Li-ion + BMS, LM2596 5 V
```

Kontrol: tümleyici filtre → açı PID (200 Hz) ← hız PI + ileri besleme (50 Hz); yön PI; ölü bölge telafisi; 40°'de motor kesme.

## Şartnameye göre durum (06.12.2026)

| Ölçüt | Alt test | Durum |
|---|---|---|
| **Ö1** Denge ve hareket | 30 s statik denge | ✅ |
| | 1 m ileri + 3 s dur / 1 m geri + 3 s dur | ⏳ Kod hazır (`git 1` ya da eldivenle 2 × İLERİ), denenecek |
| | ±10°'den toparlanma | ✅ |
| **Ö2** Eldiven | İleri/geri 0,5 m, sola/sağa 90°, 2 s içinde tepki | ⏳ Kod robota yüklendi, kalibrasyon denemesi yapılacak |
| **Ö3** Otomatik şarj | IR ile istasyonu bulma, yerleşme, şarj LED'i | ❌ Başlanmadı (IR alıcılar takılı değil) |
| **Ö4** Mobil uygulama | 1 Hz şarj + eğim, kamera takibi, rapor | ❌ Uygulama yok; robot tarafına 1 Hz veri çıkışı eklenecek |
| **Ö5** Bütünleşik görev | 4 kez tam görev | ❌ Ö1–Ö4'e bağlı |

**Diğer eksikler:**
- Acil stop butonu takılı değil (şartnamede zorunlu).
- Pil ölçüm bölücüsü (100k/27k → VN) bağlı değil: pil voltajı okunmuyor.
- İlaç kutusu yuvası yok; kutu gelince denge yeniden ayarlanmalı.
- Bluetooth bağlıyken eldiven paketleri kayboluyor (bkz. `robot/README.md`).
