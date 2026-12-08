# Robot yazılımı – ESP32

Harici kütüphane gerekmez (MPU6050 doğrudan register ile okunur).

## Yükleme (Arduino IDE)
1. Kart paketi: **esp32 by Espressif** (robotta 2.0.17 ile denendi; 3.x de derlenir).
2. `denge_robotu/denge_robotu.ino` dosyasını aç. Kart: **ESP32 Dev Module**.
3. Tools ayarları (robotta denenmiş hali):
   - Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)** (yazılım ~1.6 MB; bu bölümleme kablosuz güncellemeye izin verir. Huge APP'e dönülürse kablosuz güncelleme çalışmaz)
   - Flash Mode: **DOUT**, Flash Frequency: **40 MHz**
   - Upload Speed: **115200**
   - Erase All Flash Before Sketch Upload: Enabled ise kayıtlı ayarlar silinir, koddaki varsayılanlar geçerli olur (Bluetooth eşleşmesi de silinir, Windows'ta yeniden eşleştir).
4. Port: ESP32'nin COM portu (CP2102 sürücüsü gerekir). Yükle.
5. Seri Port Ekranı: **115200 baud**, satır sonu **Yeni satır** (ya da "NL ve CR").

PlatformIO kullanılırsa: `robot/` klasöründe `pio run -t upload`, sonra `pio device monitor`.

## Dosyalar
| Dosya | İçerik |
|---|---|
| `config.h` | Pinler (`donanim/README.md` ile aynı GPIO numaraları), döngü hızları, güvenlik sınırları |
| `ayarlar.*` | Seri porttan değiştirilen ve hafızaya kaydedilen kazançlar ve yön işaretleri |
| `imu.*` | MPU6050: ±500 °/s, ±4 g, 44 Hz filtre, gyro kalibrasyonu |
| `enkoder.*` | Kesmeli 4x enkoder okuma |
| `motor.*` | BTS7960 PWM (20 kHz, 10 bit), EN, ölü bölge telafisi |
| `guc.*` | Pil voltajı (VN) ve şarj algılama (VP) |
| `iletisim.h` | USB ve Bluetooth seri portu birlikte |
| `eldiven.*`, `GloveBytes.h` | Eldivenden ESP-NOW ile komut alma |
| `ota.*`, `../guncelle/` | Kablosuz güncelleme: robot tarafı ve bilgisayar betiği |
| `telefon.*` | Mobil uygulama ile BLE: 1 Hz şarj + eğim, telefondan komut, komut olayları |
| `denge_robotu.ino` | Kontrol döngüleri, testler, seri komutlar, BOOT tuşu ve LED |

## İlk açılış: test sırası
`donanim/README.md` §10 ile aynı sıra. **Tekerlekler havada**, ana hatta 5 A sigorta, 12 V adaptör.

| # | Komut | Beklenen | Yanlışsa |
|---|---|---|---|
| 1 | açılış mesajı | "IMU kimligi: 0x68" (bizim klon modül 0x70 yazıyor, o da çalışır) | `i2c` ile tara, kabloları kontrol et |
| 2 | `test imu` | Öne eğince `aci` artar (+) | Açı hiç değişmiyorsa IMU yan takılıdır: `set imu_eksen 0` ya da `1`. Ters değişiyorsa: `set imu_yon -1` |
| 3 | `test enk` | Tekerleği elle **ileri** 1 tur çevir: iki taraf da ~+enk_tur (bizim motorlarda ölçülen: 4117) | Eksi sayan: `set sol_enk_yon -1` / `set sag_enk_yon -1`. Sayı çok farklıysa: `set enk_tur <okunan>` |
| 4 | `test motor sol 0.2` | Sol teker **ileri** döner, sayım + | Geri dönüyorsa: `set sol_motor_yon -1` |
| 5 | `test motor sag 0.2` | Sağ teker **ileri** döner, sayım + | `set sag_motor_yon -1` |
| 6 | `test motor iki 0.2` sırasında acil stopa bas | İki motor durur | EN birleşimini kontrol et |
| 7 | `test olu sol`, `test olu sag`, `test olu sol geri`, `test olu sag geri` | Motorun dönmeye başladığı güç yazılır | Bulunan değerin ~%40'ını `set olu_sol …` / `olu_sol_g …` ile gir |
| 8 | `test pil` | Adaptör/pil voltajı doğru | Bölücü dirençlerini kontrol et |
| 9 | `kaydet` | Ayarlar kalıcı olur | |

"İleri": robotun önü IR alıcıların baktığı taraf.

## Denge ayarı (tekerlekler yerde)
Hız ve yön döngüleri 0 başlar. Önce sadece açı döngüsü ayarlanır.

1. Robotu dengede durduğu açıda elle tut → `ofset` → `kaydet`.
2. `tel 1` yaz, Arduino IDE'de Seri Çizici'yi aç.
3. Robotu dik tut → `basla`. Elini hafifçe çek. Robotu bir elinle yakalamaya hazır ol.
4. `kp`: robot düşmeye karşı koyana kadar artır (`set kp 0.08` gibi). Hızlı titreşim başlarsa biraz düşür.
5. `kd`: sallanmayı söndürene kadar artır. Vızıltı/titreme gelirse düşür.
6. Robot ayakta kalıp bir yöne kayıyorsa `ofset`'i 0.2–0.5 derecelik adımlarla düzelt.
7. Sonra hız döngüsü: `set vkp 1`, `set vki 0.3` ile başla. Robot yerinde durmalı.
8. Yön: `set tkp 0.1`. `hiz 0 0.3` ile dönmeyi dene.
9. Her iyi ayardan sonra `kaydet`.

## Bluetooth ile izleme ve ayar
ESP açılınca **CDTP_Denge** adıyla Bluetooth'ta görünür. USB ile aynı komutlar Bluetooth'tan da çalışır.
1. Windows: Ayarlar → Bluetooth ve cihazlar → Cihaz ekle → **CDTP_Denge**.
2. Eşleşince Windows iki COM portu açar (Aygıt Yöneticisi → Bağlantı noktaları). Genelde **giden (outgoing)** olan çalışır; hangisi olduğunu Bluetooth ayarlarındaki "Diğer Bluetooth ayarları → COM Bağlantı Noktaları" sekmesinde görebilirsin.
3. Arduino IDE'de o portu seç, Seri Port Ekranı'nı 115200 ile aç.
- Kod yüklemek için yine USB gerekir.

## Eldivenle kontrol (ESP-NOW)
Eldiven kodu: `eldiven/Eldiven_v2`. Protokol dosyası `GloveBytes.h` iki tarafta da **aynı** olmalı.
- Eldiven saniyede 50 kez 3 baytlık paket gönderir: komut (DUR/ILERI/GERI/SOL/SAG) + el eğimi.
- Robot sadece eldivenin MAC adresinden (`eldiven.cpp`, `ELDIVEN_MAC`) gelen paketleri kabul eder. Eldivenin kodundaki `ROBOT_MAC`, robotun `durum` komutunda yazan MAC ile aynı olmalı.
- Komutlar sadece robot dengedeyken etkilidir. En büyük hızlar: ILERI/GERI `el_hiz` (tur/s), SOL/SAG `el_donus` (tekerlek hız farkı, tur/s). İkisi de rampalı başlar ve biter.
- Eldivenden 1 s paket gelmezse robot durur ve dengede kalır (Bluetooth açıkken kısa kopmalar ölçülü hareketi kesmesin diye 1 s).
- Bilgisayar robota Bluetooth ile bağlıyken ESP-NOW paketlerinin bir kısmı kaybolur (aynı anten). 1 s zaman aşımı bu kısa kopmaları tolere eder.
- Eldiven paket gönderdiği sürece USB/Bluetooth'tan gelen `hiz` komutu yok sayılır.
- `eldiven` komutu: bağlantı, son komut ve paket sayısı.
- Wi-Fi + Bluetooth birlikte büyük yer kaplar: Arduino IDE'de **Tools → Partition Scheme → "Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)"** seç.

### Ölçülü hareket (şartname Ö2)
`el_mod = 1` (varsayılan): eldivenle verilen her komut tek bir ölçülü hareket yapar, robot sonra kendisi dengede durur.
- İLERİ / GERİ → `adim_m` (0.5 m), SOL / SAĞ → yerinde `donus_der` (90°) dönüş.
- Hareket komutun **başladığı an** tetiklenir; el eğik kalsa da tekrarlamaz. Yeni hareket için el önce düze (DUR) dönmeli.
- El düzelince süren hareket kesilmez. Farklı bir komut gelirse yenisi başlar; eldiven bağlantısı koparsa ya da `dur` yazılırsa hareket iptal olur.
- Mesafe ve açı enkoderden hesaplanır; `teker_cap` ve `iz` (iki teker arası) **ölçülüp girilmeli**.
- Kalibrasyon: `git 0.5` yaz, gerçekte gidilen yolu ölç → `set teker_cap <eski × gerçek / 0.5>`. Sonra `don 90`, gerçek açıyı ölç → `set iz <eski × 90 / gerçek>`. En sonda `kaydet`.
- Ö1 için 1 m: `git 1` ya da eldivenle iki kez İLERİ.
- `el_mod = 0`: eski sürekli kip (el eğik kaldıkça gider, hız eğimle orantılı).

## Mobil uygulama (BLE)
Uygulama: `CDTP_ARA_PROJE` (Flutter). Protokol oradaki `uygulama.md` 3. bölümle aynı (v1), uygulamada değişiklik gerekmez.
- Robot BLE'de **CDTP-ROBOT** adıyla reklam yapar (Bluetooth seri port **CDTP_Denge** de açık kalır).
- **Telemetri, 1 Hz:** eğim IMU'dan (`aci - ofset`, derece × 100), pil yüzdesi ve mV (bölücü bağlı değilken 0), şarjda, motor açık, hata (devrik ya da IMU yok).
- **Telefon komutları:** eldivenle aynı kodlar (0 DUR, 1 İLERİ, 2 GERİ, 3 SOL, 4 SAĞ) ve aynı ölçülü hareket (`adim_m`, `donus_der`). DUR süren hareketi keser, robot dengede kalır.
- **Öncelik:** eldiven paket gönderdiği sürece (son 1 s) telefon komutları **reddedilir** (DUR dahil) ve uygulamaya `reddedildi` olarak bildirilir. Eldiven susunca telefon dinlenir. Eldiven bağlanınca telefonun başlattığı hareket iptal edilir.
- Telefon bağlantısı koparsa ve son telefon komutu hareketse robot durur (dengede kalır).
- Eldiven komutları da uygulamaya `KOMUT_OLAYI` olarak gider; gecikme alanı = paketin robota gelişinden işlenmesine kadar geçen süre (ms).
- `telefon` komutu: bağlantı, gelen komut sayısı, son komut olayı.
- BLE de aynı anteni kullanır: eldiven denemesinde paket kaybı artarsa önce Bluetooth seri ekranını kapat.

## Kablosuz güncelleme (kablo takmadan yeni yazılım yükleme)
Yeni yazılım robota Bluetooth seri porttan gönderilir. Bilgisayarda ek program gerekmez (Windows PowerShell).
1. Arduino IDE'de `denge_robotu.ino` açıkken Partition Scheme'in **Minimal SPIFFS (… with OTA)** olduğundan emin ol.
2. **Sketch → Export Compiled Binary**. `denge_robotu/build/…/denge_robotu.ino.bin` oluşur.
3. Robot **durmuş** olsun (motorlar kapalı, `dur`). Robotun Bluetooth'u bilgisayarla eşleşmiş olsun.
4. Arduino IDE'de robotun Bluetooth portuna (COM6) bağlı Seri Port Ekranı açıksa **kapat**.
5. `robot/guncelle/robot_guncelle.bat` dosyasına çift tıkla. Port farklıysa: `robot_guncelle.bat COM7`.
6. Yaklaşık 2–4 dakika sürer. "BASARILI" yazınca robot yeniden başlar. Açılışta robotu hareketsiz tut.

- Bağlantı koparsa ya da veri bozulursa (MD5 tutmazsa) yeni yazılım etkin olmaz, robot eski yazılımla çalışmaya devam eder. Tekrar denemek yeterli.
- Robot dengedeyken güncelleme reddedilir.
- Aynı yöntem USB'den de çalışır: `robot_guncelle.bat COM5`.
- Ayarlar (PID, ölü bölge, teker ölçüleri) ve Bluetooth eşleşmesi güncellemede silinmez.

## Kablosuz kullanım (USB takılı değilken)
- Regülatörün 5V kablosu ESP'nin **5V** pinine takılı olmalı.
- Anahtarı açarken robot **yatık ve hareketsiz** olsun: açılışta gyro 1–2 saniye kalibre edilir.
- **Mavi LED:** sönük = bekliyor, hızlı yanıp sönüyor = robot dik ve başlamaya hazır, sürekli yanık = dengede.
- **BOOT tuşu:** LED yanıp sönerken **0.3 sn basılı tut** → denge başlar. Tekrar 0.3 sn basılı tut → motorlar durur. (Kısa basışlar ve açılıştan sonraki ilk 3 sn yok sayılır: USB çipi seri port açılırken bu pini kısaca tetikleyebiliyor.)
- Robot 40°'yi geçerse motorlar kendiliğinden durur, LED söner. Robotu dikleştir, LED yanıp sönmeye başlayınca BOOT'u tekrar 0.3 sn basılı tut.
- Anahtarı açarken BOOT'a basılı tutma: ESP yükleme moduna girer.

## Güvenlik
- Açılışta EN kapalı; motorlar sadece `basla` ya da bir motor testiyle açılır.
- Eğim 40°'yi geçerse motorlar kesilir (durum DEVRIK); devam için robotu kaldırıp `basla`.
- `hiz` komutu 1 s içinde tekrar gelmezse hedef hız 0'a döner, robot dengede kalır.
- Acil stop donanımdadır; yazılım butona basıldığını göremez (GPIO4 / P4 çıkış). **Henüz takılmadı.** Basınca robot düşer ve 40° kuralı devreye girer.
- Sadece USB ile çalışırken pil ölçümü anlamsızdır; PWM ölçeklemesi kapalı kalır.

## Henüz yok
IR alıcılarla şarj istasyonu bulma, pil ölçümü (bölücü bağlı değil), IMU INT kullanımı.
