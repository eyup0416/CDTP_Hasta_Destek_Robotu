# ÇDTP Denge Robotu – Kablolama ve Bağlantı Belgesi

YTÜ Çok Disiplinli Tasarım Projesi (2026-27 Güz) · İki tekerlekli ev içi hasta destek robotu
Son güncelleme: 03.12.2026

Bu belgede kısaltma yok: her parça kendi adıyla yazıldı. Wago'lar işlevine göre adlandırıldı (ör. "3.3V Wago'su").

## Klasörler

| Dosya | Ne var |
|---|---|
| `README.md` | Bu belge: bütün pinler ve kablolar |
| `BAGLANTI_DURUMU.md` | Kod yazılırken kullanılan bağlantı listesi (05.12.2026) |
| `CDTP_Denge_Robotu_Devre_Semasi.pdf` | 6 sayfalık devre şeması (1. sayfa: toplu bağlantı şeması) |
| `orta_kat_3d.html` | Orta katın kuş bakışı 3D haritası (tarayıcıda aç, pinlere tıkla) |
| `scripts/` | Şemaları üreten Python kodları (matplotlib + schemdraw) |

---

> **Bizim robottaki kart farklı:** Robotta 30 pinli DevKit yerine **38 pinli NodeMCU ESP-32S (CP2102)** kullanıldı. Pin adları `D25` yerine `P25` diye yazılı; GPIO numaraları aynı olduğu için bu belgedeki her `Dxx` bizim kartta `Pxx` demektir.
> - Bu kartta **5V'un yanında "GND" yazan pin aslında CMD'dir** (flash pini). Oraya GND bağlanırsa ESP açılmaz ("invalid magic" döngüsü). Gerçek GND: P12–P13 arasındaki pin ve üst sıranın uçları.
> - Acil stop henüz takılı değil; EN birleşimi doğrudan P4'e bağlı (10k GND'ye).

## 1. Parçalar

| Parça | Model | Nerede |
|---|---|---|
| Mikrodenetleyici | ESP32-WROOM-32 DevKit 30 pin + shield | Orta kat |
| IMU | MPU6050 (GY-521) | Alt kat, tekerlek ekseni hizasında, düz |
| Motor sürücü × 2 | BTS7960 | Alt kat |
| Motor × 2 | JGB37-520 12 V 333 rpm, enkoderli | Alt kat |
| Pil | 3S1P Li-ion (3 × Aspilsan INR18650A28) + A0703 3S 10A BMS + XT30 fiş | Alt kat |
| Regülatör | LM2596, çıkışı 5.0 V'a ayarlı | Orta kat |
| Şarj modülü | A0831 (5 V → 12.6 V) | Orta kat |
| Voltmetre | A0926 | Üst kat |
| IR alıcı × 2 | TSOP38238 (VS'ye 100 Ω seri, VS–GND arası 4.7 µF) | Üst kat |
| Acil stop | NC kontaklı buton | Üst kat |
| Açma/kapama anahtarı | Rocker anahtar | Gövde yüzeyi |
| Şarj pogo pini | 2 pinli manyetik pogo | Gövde arkası |
| Wago × 4 | 221-415 (5 delikli) | Orta kat |
| Sigortalar | 7.5 A (ana hat), 2 A (regülatör), 5 A (şarj) | Orta kat |
| Dirençler | 100k + 27k (pil ölçümü), 10k + 18k (şarj algılama), 10k (acil stop) | |

Eldeki sigortalar: 2 × 2 A, 1 × 7.5 A, 2 × 5 A, 2 × 10 A. 10 A ana hatta kullanılmaz. İlk motor testinde ana hatta 5 A takılır.

Kablo: kalın güç kabloları 16 AWG, motor ve 5 V hattı 20 AWG, sinyaller jumper (24–26 AWG).

---

## 2. Wago'lar (4 tane, 5 delikli)

Aynı Wago'nun 5 deliği birbirine bağlıdır. Hangi deliğe taktığın fark etmez. Kablo sayısı 5'i geçerse iki kablo aynı deliğe birlikte girer (jumper pinlerinin plastiği sökülür, yan yana konur, makaron çekilir, çekip test edilir).

### +12V Wago'su
- Açma/kapama anahtarından gelen kablo
- Sol sürücünün B+ kablosu
- Sağ sürücünün B+ kablosu
- 2 A sigortaya giden kablo → sigortanın öbür ucu regülatörün IN+ ucuna
- Voltmetrenin + kablosu + 100k direncin bir bacağı

### Güç GND Wago'su (kalın eksiler, motor akımı)
- Pilin eksisi (XT30 −) + şarj modülünün OUT− kablosu
- Sol sürücünün B− kablosu
- Sağ sürücünün B− kablosu
- Regülatörün IN− ucu
- Voltmetrenin − kablosu + 27k direncin bir bacağı

### 3.3V Wago'su
- ESP32'nin 3V3 pini
- Sol sürücünün VCC pini + sağ sürücünün VCC pini
- Sol motorun mavi teli + sağ motorun mavi teli
- IMU'nun VCC pini
- Sol IR alıcının VS bacağı + sağ IR alıcının VS bacağı

### Sinyal GND Wago'su (ince eksiler)
- ESP32'nin GND pini (3V3 pininin yanındaki)
- Sol sürücünün GND pini + sağ sürücünün GND pini + acil stop 10k direncinin alt bacağı
- Sol motorun siyah teli + sağ motorun siyah teli
- IMU'nun GND pini
- Sol IR alıcının GND bacağı + sağ IR alıcının GND bacağı

### GND kuralları (önemli)
- **Pilin eksisi, sol sürücü B− ve sağ sürücü B− mutlaka aynı Wago'da olmalı.** Ayrı olursa birkaç amperlik motor akımı ince jumper'lardan ve ESP32'den geçmeye çalışır, kablo ısınır, kartlar zarar görebilir. B− vidalı uçtur; kalın kabloyu istediğin boyda kesip aynı Wago'ya getir. Jumper'la uzatma.
- Şarj modülünün OUT−'u da pil eksisiyle aynı Wago'da kalsın.
- İnce GND'ler (ESP32, IMU, enkoder, sürücü pin GND'si) kalın eksilerden ayrı Wago'da olsun; motor gürültüsü sensörlere karışmasın.
- Bütün GND'ler elektriksel olarak zaten ortaktır (sürücünün pin GND'si kartın içinde B−'ye, regülatörün IN− ve OUT− uçları kendi içinde bağlı). Bu doğru ve gereklidir.
- Motorların siyah telleri birbirinden uzaksa biri sinyal GND, diğeri güç GND Wago'suna girebilir. Testte enkoder sayımı zıplarsa o teli uzatıp sinyal GND'ye al.

---

## 3. ESP32 pinleri

Pin isimleri kartın / shield'in üstündeki yazıya göredir. Sıraya göre değil, isme göre tak.

| ESP32 pini | Nereye gider | Kat |
|---|---|---|
| D25 | Sol sürücünün RPWM pini | Alt |
| D26 | Sol sürücünün LPWM pini | Alt |
| D27 | Sağ sürücünün RPWM pini | Alt |
| D14 | Sağ sürücünün LPWM pini | Alt |
| D32 | Sol motorun sarı teli (enkoder A) | Alt |
| D33 | Sol motorun yeşil teli (enkoder B) | Alt |
| D18 | Sağ motorun sarı teli (enkoder A) | Alt |
| D19 | Sağ motorun yeşil teli (enkoder B) | Alt |
| D21 | IMU'nun SDA pini | Alt |
| D22 | IMU'nun SCL pini | Alt |
| D23 | IMU'nun INT pini (isteğe bağlı) | Alt |
| D4 | Acil stop butonunun bir NC vidası | Üst |
| D34 | Sol IR alıcının OUT bacağı | Üst |
| D35 | Sağ IR alıcının OUT bacağı | Üst |
| VP (GPIO36) | Şarj algılama: 10k ve 18k direncin birleştiği nokta | Orta |
| VN (GPIO39) | Pil ölçümü: 100k ve 27k direncin birleştiği nokta | Orta |
| 3V3 | 3.3V Wago'su | Orta |
| GND (3V3 yanındaki) | Sinyal GND Wago'su | Orta |
| VIN | Regülatörün OUT+ ucu (5 V) | Orta |
| GND (VIN yanındaki) | Regülatörün OUT− ucu | Orta |

Kullanılmayacak pinler: D6–D11 (flash), D0, D2, D5, D12, D15, TX0, RX0, TX2, RX2, D13.

---

## 4. Motor sürücüler (BTS7960) – her birinin bağlantısı

Sol / sağ sürücü diye bir fark yok; hangi motora bağlıysa o adı alır. Robotun önünü belirle (ör. IR alıcıların baktığı taraf), arkadan bakınca soldaki tekerlek sol motordur. Sürücülerin üstüne "SOL" / "SAĞ" bandı yapıştır.

| Sürücü pini | Sol sürücü | Sağ sürücü |
|---|---|---|
| RPWM | ESP32 D25 | ESP32 D27 |
| LPWM | ESP32 D26 | ESP32 D14 |
| R_EN | EN birleşimi | EN birleşimi |
| L_EN | EN birleşimi | EN birleşimi |
| R_IS | boş | boş |
| L_IS | boş | boş |
| VCC | 3.3V Wago'su | 3.3V Wago'su |
| GND (pin) | Sinyal GND Wago'su | Sinyal GND Wago'su |
| B+ (vida) | +12V Wago'su | +12V Wago'su |
| B− (vida) | Güç GND Wago'su | Güç GND Wago'su |
| M+ (vida) | Sol motorun kırmızı teli | Sağ motorun kırmızı teli |
| M− (vida) | Sol motorun beyaz teli | Sağ motorun beyaz teli |

- VCC'ye 3.3 V verilir (motorlar 12 V'u B+/B−'den alır). VCC sadece sürücünün küçük mantık devresini besler.
- B+ ile B−'yi karıştırma: B− eksidir, GND'ye gider. B−'yi +12V'ye takarsan sürücü yanar.

## 5. Motor kablosu (JGB37-520, 6 tel)

| Tel | Ne | Nereye |
|---|---|---|
| Kırmızı | Motor + | Sürücünün M+ vidası |
| Beyaz | Motor − | Sürücünün M− vidası |
| Mavi | Enkoder besleme | 3.3V Wago'su (12V'ye takma, enkoder yanar) |
| Siyah | Enkoder GND | Sinyal GND Wago'su |
| Sarı | Enkoder A | Sol: D32 / Sağ: D18 |
| Yeşil | Enkoder B | Sol: D33 / Sağ: D19 |

Enkoder telleri çok ince (~28–30 AWG). Wago'ya doğrudan girmez; 20 AWG kabloyla uzat: önce makaronu geçir, iki ucu bük (mümkünse bir damla lehim), makaronu ısıt, 20 AWG'nin ucunu 11 mm soyup Wago'ya tak.

## 6. IMU (MPU6050 / GY-521)

| IMU pini | Nereye |
|---|---|
| VCC | 3.3V Wago'su |
| GND | Sinyal GND Wago'su |
| SCL | ESP32 D22 |
| SDA | ESP32 D21 |
| INT | ESP32 D23 (isteğe bağlı) |
| XDA, XCL, AD0 | boş (I²C adresi 0x68) |

Yerleşim: tam ortada olması şart değil, tekerlek eksenine yakın yükseklikte ve dümdüz olsun. X ekseni ileri. Distansla sağlam sabitle, köpüklü bant kullanma.

---

## 7. EN birleşimi ve acil stop

R_EN ve L_EN robotun sağı/solu değildir; her sürücünün içindeki iki yarım köprünün izin pinleridir. Motorun dönmesi için ikisi de açık olmalı. Dördü birleşir:

```
Sol R_EN ─┐
Sol L_EN ─┤
Sağ R_EN ─┼──●──── [ACİL STOP, NC kontak] ──── ESP32 D4
Sağ L_EN ─┘  │
           10k direnç
             │
     Sinyal GND Wago'su
```

Nasıl yapılır:
1. Her sürücüde R_EN ve L_EN'e birer jumper tak, öbür uçlarını birbirine bük → her sürücüden tek EN ucu.
2. İki sürücünün EN ucu + 10k direncin bir bacağı + acil stoptan gelen kablo: birbirine bük, mümkünse lehimle, makaron çek.
3. 10k direncin diğer bacağı → sinyal GND Wago'su.

Acil stop: butonun **NC** (normalde kapalı, genelde kırmızı / 1–2) bloğu kullanılır. Bir vidaya ESP32 D4'ten gelen kablo, öbürüne EN birleşimine giden kablo. Multimetre ötme modunda: basılı değilken ötmeli, basınca susmalı.

10k direnç gereklidir: butona basınca EN pinleri boşta kalmasın, kesin 0'a çekilsin ve motorlar kesin dursun.

Acil stop henüz takılı değilse test için EN birleşimini doğrudan ESP32 D4'e bağla, 10k yine GND'ye; buton gelince araya ekle.

---

## 8. Güç tarafı

```
Pil + (XT30) ──●── 7.5A sigorta ── Açma/kapama anahtarı ── +12V Wago'su
               │
               └── 5A sigorta ── Şarj modülü OUT+

+12V Wago'su ── 2A sigorta ── Regülatör IN+      Regülatör OUT+ (5 V) ── ESP32 VIN
Güç GND Wago'su ────────────── Regülatör IN−      Regülatör OUT− ──────── ESP32 GND (VIN yanı)

Şarj pogo + ── Şarj modülü IN+ (+ 10k direnç)     ┐ 10k–18k birleşimi → ESP32 VP
Şarj pogo − ── Şarj modülü IN− (+ 18k direnç)     ┘ (5 V → 3.2 V)

+12V Wago'su ── 100k ──●── 27k ── Güç GND Wago'su    ● → ESP32 VN  (12.6 V → 2.68 V)
```

- Lehim noktası: pil +, 7.5 A sigorta ve 5 A sigorta (16 AWG, lehimle).
- Regülatör çıkışını ESP32'ye bağlamadan önce multimetreyle 5.0 V'a ayarla.
- 12 V adaptör testinde adaptörün + ucu lehim noktasına, − ucu güç GND Wago'suna.

---

## 9. Montaj notları
- **Distans:** vida alttan dişi uca girer, erkek uç yukarı kartın deliğinden geçer, üstten normal somun. Fiberli somunlar motor braketleri için.
- **Motor kablo deliği:** kenardan U oyuk (~12 mm) ya da 14–15 mm delik. Enkoder kabloları ayrı delikten yukarı çıkar.
- **Jumper pinini Wago'ya takmak:** erkek pin doğrudan girer. İki pin aynı deliğe ancak plastikleri sökülünce: yan yana (üst üste değil), makaronla birlikte, sonuna kadar itilmiş, dışarıda çıplak metal kalmadan. Her kabloyu ayrı ayrı çek, multimetreyle ötme testi yap.
- **Çıplak ince tel:** 11 mm soy, ikiye katla, bük, tak.

## 10. Test sırası
1. Pil takılmadan, 12 V adaptör + ana hatta 5 A sigorta ile başla. Tekerlekler havada.
2. Regülatör çıkışı 5.0 V mu? Sonra ESP32'yi bağla.
3. 3.3V Wago'sunda 3.3 V var mı?
4. IMU I²C taraması (adres 0x68).
5. Tekerleği elle bir tur çevir: iki enkoder de aynı sayıyı veriyor mu?
6. Motorları düşük PWM ile tek tek döndür; ters dönen olursa kodda düzelt.
7. Acil stopa bas: iki motor da durmalı.
8. En son pil.

## 11. Kontrol algoritması (plan)
- Tümleyici filtre α = 0.98, 200 Hz
- Kademeli PID: iç döngü açı (200 Hz), dış döngü hız (50 Hz), yön için PI
- Ölü bölge telafisi, PWM 12 / pil voltajı ile ölçeklenir
- 40°'yi geçerse motorlar kesilir; 1 saniye komut gelmezse durur ve dengede kalır
- DUR komutu: el ortada düz tutulur

## 12. Açık konular
- Röle ve mikroşalterin yeri henüz belli değil.
- Shield'in G/V/S sıraları ve V jumper'ı kontrol edilmedi.
- PDF'in 2–6. sayfalarında hâlâ parça kodları (U1, X3 vb.) var; 1. sayfa ve bu belge kodsuz.
