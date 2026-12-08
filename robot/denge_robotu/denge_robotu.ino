// ÇDTP Denge Robotu - ESP32 ana program
// Kurulum, komutlar ve test sırası: firmware/README.md
//
// Kontrol: tümleyici filtre (200 Hz) -> açı PID (200 Hz) <- hız PI (50 Hz)
//          yön PI (50 Hz), ölü bölge telafisi, PWM pil voltajıyla ölçeklenir.
// Güvenlik: 40° üstü motorlar kesilir; 1 s hız komutu gelmezse hedef hız 0 olur.
// Komut kaynağı: eldiven paket gönderdiği sürece eldiven dinlenir, telefon (BLE) komutları reddedilir.
//                Eldiven kapalıyken telefon dinlenir. Telefona 1 Hz şarj ve IMU eğimi gider.

#include "config.h"
#include "ayarlar.h"
#include "imu.h"
#include "motor.h"
#include "enkoder.h"
#include "guc.h"
#include "iletisim.h"
#include "eldiven.h"
#include "telefon.h"
#include "ota.h"

Iletisim Log;  // USB + Bluetooth

// ---------------- Durum ----------------
const uint8_t BEKLE = 0, DENGE = 1, DEVRIK = 2;
const char* DURUM_AD[] = {"BEKLE", "DENGE", "DEVRIK"};
uint8_t durum = BEKLE;

// ---------------- Kontrol değişkenleri ----------------
float aci = 0;            // filtreli açı (ofset çıkarılmamış), derece
float aciHizi = 0;        // derece/s
bool aciHazir = false;
float hedefAci = 0;       // hız döngüsünün istediği eğim
float donusCikis = 0;     // yön döngüsünün motor farkı
float u = 0;              // açı döngüsü çıkışı (-1..1)
float aIntegral = 0, vIntegral = 0, tIntegral = 0;
float vSol = 0, vSag = 0; // tekerlek hızları, tur/s (ileri +)
int32_t oncekiSol = 0, oncekiSag = 0;
float hedefHiz = 0, hedefDonus = 0, rampHiz = 0, rampDonus = 0;
bool durusHizli = false;  // DUR sonrası hız rampası iki kat hızlı iner (hedef hız 0'a ulaşınca kapanır)
bool eldivenKontrolde = false;

// Ölçülü hareket: bir komut = belli mesafe ya da açı, sonra dengede dur
const uint8_t H_YOK = 0, H_DUZ = 1, H_DONUS = 2;
uint8_t hareket = H_YOK;
float hareketHedef = 0;   // H_DUZ: teker turu (ortalama), H_DONUS: teker turu farkı (sağ - sol); işaretli
float hBasSol = 0, hBasSag = 0;  // başlangıçtaki teker konumları (tur)
uint32_t sonKomutMs = 0;
uint32_t tik = 0, gecikme = 0, imuHata = 0;
uint32_t sonTikUs = 0;
bool telemetri = false;
bool imuVar = false;

// ---------------- Test ----------------
const uint8_t T_YOK = 0, T_IMU = 1, T_ENK = 2, T_MOTOR = 3, T_OLU = 4, T_PIL = 5;
uint8_t test = T_YOK;
int testTaraf = 0;        // 0 sol, 1 sağ, 2 ikisi
float testGuc = 0;
int testYon = 1;           // olu bolge testi: 1 ileri, -1 geri
uint32_t testSayac = 0;
int32_t testBasSol = 0, testBasSag = 0;

// ================================================================
void setup() {
  Log.begin(BT_ADI);
  motorBaslat();            // EN kapalı başlar
  pinMode(PIN_DUGME, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  delay(300);
  ayarlarYukle();
  enkBaslat();
  gucBaslat();

  Log.println();
  Log.println(F("=== CDTP Denge Robotu ==="));
  imuVar = imuBaslat();
  if (!imuVar) {
    Log.println(F("UYARI: IMU cevap vermiyor. 'i2c' ile tara. Denge baslatilamaz."));
  } else {
    Log.printf("IMU kimligi: 0x%02X\n", imuKimlik());
    // Açılış kalibrasyonu: robot kıpırdıyorsa 5 kez dener. Hiçbiri temiz değilse kayıtlı sapma kullanılır.
    // Her durumda robot dengede değilken sapma arka planda takip edilir (imuBiasTakip), yani robot
    // 1 saniye hareketsiz kalınca kendiliğinden düzelir.
    Log.println(F("Gyro kalibrasyonu: robotu 2 saniye kipirdatma..."));
    bool temiz = false;
    for (int deneme = 0; deneme < 5 && !temiz; deneme++) {
      temiz = imuGyroKalibre(400);
      if (!temiz) Log.println(F("  hareket var, tekrar deneniyor..."));
    }
    if (temiz) imuBiasKaydet();
    else if (imuBiasYukle()) Log.println(F("UYARI: robot hep hareketliydi, kayitli gyro sapmasi kullaniliyor."));
    else Log.println(F("UYARI: kalibrasyon temiz degil. Robot 1 s hareketsiz kalinca kendisi duzeltir."));
    Log.printf("Gyro sapmasi: %.3f derece/s\n", imuGyroBias());
  }
  if (eldivenBaslat()) Log.println(F("ESP-NOW acik: eldiven komutlari dinleniyor."));
  else Log.println(F("UYARI: ESP-NOW baslatilamadi, eldiven calismaz."));
  eldivenDurum(Log);
  if (telefonBaslat(BLE_ADI)) Log.printf("BLE acik: mobil uygulama '%s' adiyla bulur.\n", BLE_ADI);
  else Log.println(F("UYARI: BLE baslatilamadi, mobil uygulama baglanamaz."));
  telefonKomutFonksiyonu(telefonKomutu);
  oncekiSol = enkSol();
  oncekiSag = enkSag();
  Log.printf("Pil: %.2f V\n", pilVoltaji());
  Log.printf("Bluetooth adi: %s\n", BT_ADI);
  Log.println(F("Komutlar icin: yardim"));
  sonTikUs = micros();
}

void loop() {
  seriOku();
  uint32_t simdi = micros();
  if (simdi - sonTikUs >= IC_DONGU_US) {
    sonTikUs += IC_DONGU_US;
    if (simdi - sonTikUs > 10 * IC_DONGU_US) sonTikUs = simdi;  // çok geride kaldıysa yakalamaya çalışma
    if (simdi - sonTikUs > IC_DONGU_US) gecikme++;
    tik++;
    kontrolAdimi();
    testAdimi();
    dugmeVeLed();
    if (telemetri && tik % 10 == 0) telemetriYaz();
    if (tik % (TELEFON_TELEMETRI_MS * 1000 / IC_DONGU_US) == 0) telefonTelemetriYaz();
  }
  telefonGuncelle();  // telefon komutları ve 1 Hz telemetri gönderimi (bloklamaz)
}

// ================================================================
// Kontrol
// ================================================================
void kontrolAdimi() {
  float ivmeAci, hiz;
  if (!imuVar || !imuOku(ivmeAci, hiz)) {
    imuHata++;
    if (durum == DENGE) {
      motorDurdur();
      durum = DEVRIK;
      Log.println(F("! IMU okunamadi, motorlar kesildi."));
    }
    return;
  }
  aciHizi = hiz;
  // Dengede değilken gyro sapmasını takip et (robot hareketsizse 1 saniyede bir günceller)
  if (durum != DENGE && test == T_YOK) {
    float eskiB, yeniB;
    if (imuBiasTakip(eskiB, yeniB) && fabsf(yeniB - eskiB) > 0.3f)
      Log.printf("Gyro sapmasi duzeltildi: %.2f -> %.2f derece/s\n", eskiB, yeniB);
  }
  if (!aciHazir) {
    aci = ivmeAci;
    aciHazir = true;
  }
  aci = A.alfa * (aci + hiz * DT) + (1.0f - A.alfa) * ivmeAci;

  if (tik % DIS_DONGU_BOLEN == 0) disDongu();

  if (durum != DENGE) return;

  float egim = aci - A.ofset;
  if (fabsf(egim) > DEVRILME_ACISI) {
    motorDurdur();
    durum = DEVRIK;
    Log.printf("! Devrildi (%.1f derece). Motorlar kesildi. Kaldirip 'basla' yaz.\n", egim);
    return;
  }

  float hata = egim - hedefAci;
  if (A.ki > 0) {
    aIntegral += hata * DT;
    float lim = 0.3f / A.ki;
    aIntegral = constrain(aIntegral, -lim, lim);
  }
  u = A.kp * hata + A.ki * aIntegral + A.kd * aciHizi;
  u = constrain(u, -1.0f, 1.0f);

  float k = voltajKatsayisi();
  motorSur((u - donusCikis) * k, (u + donusCikis) * k);
}

void disDongu() {
  const float dt = DT * DIS_DONGU_BOLEN;
  int32_t s = enkSol(), g = enkSag();
  float hs = A.sol_enk_yon * (s - oncekiSol) / A.enk_tur / dt;
  float hg = A.sag_enk_yon * (g - oncekiSag) / A.enk_tur / dt;
  oncekiSol = s;
  oncekiSag = g;
  vSol += 0.3f * (hs - vSol);
  vSag += 0.3f * (hg - vSag);

  gucGuncelle();

  // Eldiven: paket geliyorsa komutu o belirler (USB/Bluetooth 'hiz' komutunun yerine geçer)
  if (eldivenAktif(ELDIVEN_ZAMAN_ASIMI_MS)) {
    if (!eldivenKontrolde) {
      // Eldiven açıldı: bundan sonra telefon dinlenmez, telefonun başlattığı hareket iptal
      Log.println(F("Eldiven baglandi: telefon komutlari dinlenmiyor."));
      hareketIptal();
    }
    Command k = eldivenKomut();
    static Command oncekiK = Command::Stop;
    if (k != oncekiK) {
      Log.printf("Eldiven komutu: %s\n", commandText(k));
      // Telefona komut olayı: gecikme = paketin gelişinden işlenmesine kadar geçen süre (ms)
      uint8_t sonuc = (k == Command::Stop || durum == DENGE) ? SONUC_UYGULANDI : SONUC_REDDEDILDI;
      uint32_t yas = eldivenPaketYasi();
      uint16_t gecikme = yas < GECIKME_BILINMIYOR ? (uint16_t)yas : GECIKME_BILINMIYOR - 1;
      telefonKomutOlayi(static_cast<uint8_t>(k), KAYNAK_ELDIVEN, sonuc, gecikme);
      // Ölçülü kipte yalnız komutun başladığı an hareket başlar (el eğik kalsa da tekrarlamaz).
      // El düzelince (DUR) süren hareket kesilmez: robot mesafeyi/açıyı tamamlayıp kendisi durur.
      if (A.el_mod > 0.5f && durum == DENGE) {
        if (k == Command::Forward) hareketBaslat(H_DUZ, A.adim_m);
        else if (k == Command::Backward) hareketBaslat(H_DUZ, -A.adim_m);
        else if (k == Command::Left) hareketBaslat(H_DONUS, A.donus_der);
        else if (k == Command::Right) hareketBaslat(H_DONUS, -A.donus_der);
      }
      oncekiK = k;
    }
    if (A.el_mod <= 0.5f) {
      // Sürekli kip: hız elin eğimiyle orantılı (eşikte %50, 40° ve üstü %100)
      int ex = 0, ey = 0;
      float oran = 0.5f;
      if (eldivenEgim(ex, ey)) {
        int ea = (k == Command::Forward || k == Command::Backward) ? abs(ey) : abs(ex);
        oran = constrain(0.5f + (ea - 22) / 36.0f, 0.5f, 1.0f);
      }
      hedefHiz = k == Command::Forward ? A.el_hiz * oran : k == Command::Backward ? -A.el_hiz * oran : 0.0f;
      hedefDonus = k == Command::Left ? A.el_donus * oran : k == Command::Right ? -A.el_donus * oran : 0.0f;
    }
    sonKomutMs = millis();
    eldivenKontrolde = true;
  } else if (eldivenKontrolde) {
    Log.println(F("Eldiven baglantisi koptu: duruyor. Telefon komutlari dinleniyor."));
    hareketIptal();
    hedefHiz = 0;  // eldiven sustu: dur ama dengede kal
    hedefDonus = 0;
    eldivenKontrolde = false;
  }
  if (hareket != H_YOK) {
    hareketAdimi();
    sonKomutMs = millis();  // ölçülü hareket kendi komutunu üretir
  }
  if (millis() - sonKomutMs > KOMUT_ZAMAN_ASIMI_MS) {
    hedefHiz = 0;
    hedefDonus = 0;
  }
  if (durusHizli && fabsf(rampHiz) < 0.01f && fabsf(rampDonus) < 0.01f) durusHizli = false;
  float adim = HIZ_IVME * (durusHizli ? 2.0f : 1.0f) * dt;
  rampHiz += constrain(hedefHiz - rampHiz, -adim, adim);
  float adimD = DONUS_IVME * (durusHizli ? 2.0f : 1.0f) * dt;
  rampDonus += constrain(hedefDonus - rampDonus, -adimD, adimD);

  if (durum != DENGE) {
    hedefAci = 0;
    donusCikis = 0;
    return;
  }

  // Hız: yavaşsa öne eğil (öne eğik durmak için tekerlek ileri ivmelenir)
  float vHata = rampHiz - 0.5f * (vSol + vSag);
  if (A.vki > 0) {
    vIntegral += vHata * dt;
    float lim = A.max_egim / A.vki;
    vIntegral = constrain(vIntegral, -lim, lim);
  }
  // İleri besleme: komut gelir gelmez gidiş yönüne eğil, hız hatasının birikmesini bekleme
  hedefAci = constrain(A.vkp * vHata + A.vki * vIntegral + A.vff * rampHiz, -A.max_egim, A.max_egim);

  // Yön: + hedefDonus = sola dön (sağ teker daha hızlı)
  float tHata = rampDonus - (vSag - vSol);
  if (A.tki > 0) {
    tIntegral += tHata * dt;
    float lim = 0.3f / A.tki;
    tIntegral = constrain(tIntegral, -lim, lim);
  }
  donusCikis = constrain(A.tkp * tHata + A.tki * tIntegral, -0.3f, 0.3f);
}

void basla() {
  if (!imuVar) { Log.println(F("IMU yok, baslatilamaz.")); return; }
  float egim = aci - A.ofset;
  if (fabsf(egim) > BASLAMA_ACISI) {
    Log.printf("Egim %.1f derece. Robotu dik tut (+-%.0f icinde) ve tekrar dene.\n", egim, BASLAMA_ACISI);
    return;
  }
  aIntegral = vIntegral = tIntegral = 0;
  hedefAci = donusCikis = u = 0;
  hedefHiz = hedefDonus = rampHiz = rampDonus = 0;
  hareket = H_YOK;
  durum = DENGE;
  motorEtkin(true);
  Log.println(F("Denge basladi. Durdurmak icin: dur"));
}

void dur() {
  motorDurdur();
  durum = BEKLE;
  u = 0;
  hareketIptal();
  Log.println(F("Motorlar durdu."));
}

// ---------------- Ölçülü hareket ----------------
// Teker konumu, tur (ileri +)
float konumSol() { return A.sol_enk_yon * enkSol() / A.enk_tur; }
float konumSag() { return A.sag_enk_yon * enkSag() / A.enk_tur; }

// tur: H_DUZ için metre, H_DONUS için derece (+ sola)
void hareketBaslat(uint8_t tur, float miktar) {
  if (durum != DENGE) { Log.println(F("Once dengeyi baslat.")); return; }
  float cevre = PI * A.teker_cap;
  hareket = tur;
  hBasSol = konumSol();
  hBasSag = konumSag();
  if (tur == H_DUZ) {
    hareketHedef = miktar / cevre;
    Log.printf("Hareket: %+.2f m (%.2f tur)\n", miktar, hareketHedef);
  } else {
    // Yerinde dönüş: (sağ - sol) teker yolu = açı(rad) * iz
    hareketHedef = (miktar * PI / 180.0f) * A.iz / cevre;
    Log.printf("Donus: %+.0f derece (teker farki %.2f tur)\n", miktar, hareketHedef);
  }
}

void hareketIptal() {
  if (hareket != H_YOK) Log.println(F("Hareket iptal."));
  hareket = H_YOK;
  hedefHiz = 0;
  hedefDonus = 0;
  // Konum hafızasını sıfırla: robot geride kaldığı yolu tamamlamaya çalışmasın, olduğu yerde dursun.
  // (Hız döngüsünün integrali = hedef konuma göre geride kalınan yol. Sıfırlanmazsa DUR'dan sonra
  //  robot bir süre daha gidiyordu.)
  vIntegral = 0;
  tIntegral = 0;
  durusHizli = true;
}

// 50 Hz: kalan yola göre hız; hedefe yaklaşınca yavaşla, gelince dur
void hareketAdimi() {
  if (durum != DENGE) { hareket = H_YOK; hedefHiz = hedefDonus = 0; return; }
  float dSol = konumSol() - hBasSol, dSag = konumSag() - hBasSag;
  float gidilen = hareket == H_DUZ ? 0.5f * (dSol + dSag) : (dSag - dSol);
  float kalan = hareketHedef - gidilen;
  float isaret = hareketHedef >= 0 ? 1.0f : -1.0f;
  if (kalan * isaret <= 0.0f) {
    float cevre = PI * A.teker_cap;
    if (hareket == H_DUZ) Log.printf("Hareket bitti: %.2f m\n", gidilen * cevre);
    else Log.printf("Donus bitti: %.0f derece\n", gidilen * cevre / A.iz * 180.0f / PI);
    hareket = H_YOK;
    hedefHiz = 0;
    hedefDonus = 0;
    return;
  }
  float enBuyuk = hareket == H_DUZ ? A.el_hiz : A.el_donus;
  // Yavaşlama: v = sqrt(2 a s); en az 0.08 tur/s ile hedefe sürün
  float v = constrain(sqrtf(2.0f * A.yavas_ivme * fabsf(kalan)), 0.08f, enBuyuk);
  if (hareket == H_DUZ) { hedefHiz = isaret * v; hedefDonus = 0; }
  else { hedefDonus = isaret * v; hedefHiz = 0; }
}

// ---------------- Telefon (BLE) ----------------
// Telefondan gelen komut (telefonGuncelle() içinden, ana döngüde çağrılır).
// Eldivenle aynı kodlar ve aynı ölçülü hareket: İLERİ/GERİ adim_m, SOL/SAĞ donus_der, DUR hareketi keser.
// Eldiven paket gönderdiği sürece telefon dinlenmez: komut reddedilir (DUR dahil).
void telefonKomutu(uint8_t komut) {
  Command k = static_cast<Command>(komut);
  if (eldivenAktif(ELDIVEN_ZAMAN_ASIMI_MS)) {
    Log.printf("Telefon komutu %s reddedildi: eldiven acik.\n", commandText(k));
    telefonKomutOlayi(komut, KAYNAK_TELEFON, SONUC_REDDEDILDI);
    return;
  }
  Log.printf("Telefon komutu: %s\n", commandText(k));
  if (k == Command::Stop) {
    hareketIptal();
    telefonKomutOlayi(komut, KAYNAK_TELEFON, SONUC_UYGULANDI);
    return;
  }
  if (durum != DENGE) {
    Log.println(F("Once dengeyi baslat."));
    telefonKomutOlayi(komut, KAYNAK_TELEFON, SONUC_REDDEDILDI);
    return;
  }
  if (k == Command::Forward) hareketBaslat(H_DUZ, A.adim_m);
  else if (k == Command::Backward) hareketBaslat(H_DUZ, -A.adim_m);
  else if (k == Command::Left) hareketBaslat(H_DONUS, A.donus_der);
  else if (k == Command::Right) hareketBaslat(H_DONUS, -A.donus_der);
  telefonKomutOlayi(komut, KAYNAK_TELEFON, SONUC_UYGULANDI);
}

// Telefona giden değerler. Eğim IMU'dan (tümleyici filtre, ofset çıkarılmış), derece x 100.
// Pil bölücüsü bağlı değilken (ölçüm 8 V altı) yüzde ve mV 0 gider: uygulama 0'ı "bilinmiyor" sayar.
void telefonTelemetriYaz() {
  float v = pilVoltaji();
  bool pilVar = v >= 8.0f;
  float oran = constrain((v - PIL_BOS_VOLTAJ) / (PIL_DOLU_VOLTAJ - PIL_BOS_VOLTAJ), 0.0f, 1.0f);
  uint8_t yuzde = pilVar ? (uint8_t)lroundf(oran * 100.0f) : 0;
  uint16_t mv = pilVar ? (uint16_t)lroundf(v * 1000.0f) : 0;
  int16_t egim = (int16_t)constrain(lroundf((aci - A.ofset) * 100.0f), -32768L, 32767L);
  bool hata = !imuVar || durum == DEVRIK;
  telefonTelemetri(yuzde, sarjda(), imuVar ? egim : 0, mv, motorEtkinMi(), hata);
}

// Kablosuz kullanım: BOOT tuşu başlat/durdur, mavi LED durum.
//   LED sürekli yanık: dengede
//   LED hızlı yanıp sönüyor: robot dik, BOOT'a basınca başlar
//   LED sönük: bekliyor (robot yatık) ya da devrildi
// BOOT tuşu en az DUGME_TUTMA_MS basılı tutulunca bir kez çalışır.
// Sebep: USB çipi, seri port açılırken GPIO0'ı birkaç milisaniye LOW yapabiliyor;
// kısa basışı kabul etseydik kablo takılınca robot kendiliğinden dengeye geçerdi.
const uint32_t DUGME_TUTMA_MS = 300;
const uint32_t DUGME_ACILIS_BEKLEME_MS = 3000;

void dugmeVeLed() {
  static uint32_t basmaBaslangic = 0;
  static bool islendi = false;
  bool basili = digitalRead(PIN_DUGME) == LOW && millis() > DUGME_ACILIS_BEKLEME_MS;
  if (!basili) {
    basmaBaslangic = 0;
    islendi = false;
  } else if (basmaBaslangic == 0) {
    basmaBaslangic = millis();
  } else if (!islendi && millis() - basmaBaslangic >= DUGME_TUTMA_MS && test == T_YOK) {
    islendi = true;
    if (durum == DENGE) dur();
    else basla();
  }
  bool led;
  if (durum == DENGE) led = true;
  else if (imuVar && fabsf(aci - A.ofset) < BASLAMA_ACISI) led = (millis() / 125) % 2;
  else led = false;
  digitalWrite(PIN_LED, led ? HIGH : LOW);
}

// ================================================================
// Testler (README'deki test sırası)
// ================================================================
void testBitir() {
  if (test == T_MOTOR || test == T_OLU) motorDurdur();
  test = T_YOK;
}

float yonluSayim(int taraf, int32_t fark) {
  return (taraf == 0 ? A.sol_enk_yon : A.sag_enk_yon) * fark;
}

void testBasla(const char* tur, const char* a2, const char* a3) {
  if (durum == DENGE) { Log.println(F("Once 'dur' yaz.")); return; }
  if (!tur) { Log.println(F("test imu | enk | pil | motor <sol|sag|iki> [guc] | olu <sol|sag>")); return; }
  testSayac = 0;
  testBasSol = enkSol();
  testBasSag = enkSag();
  int taraf = -1;
  if (a2) taraf = !strcmp(a2, "sol") ? 0 : !strcmp(a2, "sag") ? 1 : !strcmp(a2, "iki") ? 2 : -1;

  if (!strcmp(tur, "imu")) {
    Log.println(F("Robotu one egince 'aci' artmali (+). Bitirmek icin Enter."));
    test = T_IMU;
  } else if (!strcmp(tur, "enk")) {
    Log.println(F("Tekerlekleri elle ILERI yonde 1 tam tur cevir. Iki taraf da yaklasik +enk_tur saymali. Bitirmek icin Enter."));
    test = T_ENK;
  } else if (!strcmp(tur, "pil")) {
    Log.println(F("Pil ve sarj voltaji. Bitirmek icin Enter."));
    test = T_PIL;
  } else if (!strcmp(tur, "motor")) {
    if (taraf < 0) { Log.println(F("test motor <sol|sag|iki> [guc -0.6..0.6]")); return; }
    testTaraf = taraf;
    testGuc = a3 ? constrain(atof(a3), -0.6f, 0.6f) : 0.2f;
    Log.printf("Motor testi: %s, guc %.2f, 2 saniye. Teker ILERI donmeli (guc +ise).\n", a2, testGuc);
    motorEtkin(true);
    motorHam(taraf != 1 ? testGuc : 0, taraf != 0 ? testGuc : 0);
    test = T_MOTOR;
  } else if (!strcmp(tur, "olu")) {
    if (taraf < 0 || taraf > 1) { Log.println(F("test olu <sol|sag> [geri]")); return; }
    testTaraf = taraf;
    testYon = (a3 && !strcmp(a3, "geri")) ? -1 : 1;
    testGuc = 0;
    Log.printf("Olu bolge testi (%s, %s): guc yavasca artiyor...\n", a2, testYon > 0 ? "ileri" : "geri");
    motorEtkin(true);
    test = T_OLU;
  } else {
    Log.println(F("Bilinmeyen test."));
  }
}

void testAdimi() {
  if (test == T_YOK) return;
  testSayac++;
  int32_t ds = enkSol() - testBasSol, dg = enkSag() - testBasSag;

  if (test == T_IMU && testSayac % 20 == 0) {
    float ia, h;
    imuOku(ia, h);
    int16_t r[7];
    imuSonHam(r);
    Log.printf("aci:%.2f ivme_aci:%.2f hiz:%.1f egim(ofsetli):%.2f  ham ax:%d ay:%d az:%d gx:%d gy:%d\n",
                  aci, ia, h, aci - A.ofset, r[0], r[1], r[2], r[4], r[5]);
  } else if (test == T_ENK && testSayac % 20 == 0) {
    Log.printf("sol:%ld (%.2f tur)  sag:%ld (%.2f tur)\n", (long)yonluSayim(0, ds), yonluSayim(0, ds) / A.enk_tur,
                  (long)yonluSayim(1, dg), yonluSayim(1, dg) / A.enk_tur);
  } else if (test == T_PIL && testSayac % 100 == 0) {
    Log.printf("pil:%.2f V  sarj girisi:%.2f V  sarjda:%s  ham VN:%d mV\n", pilVoltaji(), sarjVoltaji(),
                  sarjda() ? "evet" : "hayir", analogReadMilliVolts(PIN_PIL));
  } else if (test == T_MOTOR && testSayac >= 400) {
    motorDurdur();
    Log.printf("Bitti. sol: %+ld sayim, sag: %+ld sayim (guc + ise ikisi de + olmali)\n",
                  (long)yonluSayim(0, ds), (long)yonluSayim(1, dg));
    if (testTaraf != 1 && labs(ds) < 5) Log.println(F("  Sol enkoder saymadi: motor donmedi mi, enkoder kablosu mu?"));
    if (testTaraf != 0 && labs(dg) < 5) Log.println(F("  Sag enkoder saymadi: motor donmedi mi, enkoder kablosu mu?"));
    test = T_YOK;
  } else if (test == T_OLU && testSayac % 10 == 0) {
    int32_t d = testTaraf == 0 ? ds : dg;
    if (labs(d) >= 8) {
      motorDurdur();
      Log.printf("Motor (%s, %s) %.3f gucte donmeye basladi. Ayari degistirmedim; 'set' ile ayarla.\n",
                 testTaraf == 0 ? "sol" : "sag", testYon > 0 ? "ileri" : "geri", testGuc);
      test = T_YOK;
      return;
    }
    testGuc += 0.005f;
    if (testGuc > 0.5f) {
      motorDurdur();
      Log.println(F("0.5 gucte bile donmedi. EN, B+/B-, motor kablolarini kontrol et."));
      test = T_YOK;
      return;
    }
    float g = testYon * testGuc;
    motorHam(testTaraf == 0 ? g : 0, testTaraf == 1 ? g : 0);
  }
}

// ================================================================
// Seri port
// ================================================================
char satir[96];
uint8_t satirUz = 0;

void seriOku() {
  while (Log.available()) {
    char c = Log.read();
    if (c == '\r') continue;
    if (c == '\n') {
      satir[satirUz] = 0;
      komutIsle(satir);
      satirUz = 0;
    } else if (satirUz < sizeof(satir) - 1) {
      satir[satirUz++] = c;
    }
  }
}

void komutIsle(char* s) {
  if (test != T_YOK) {
    testBitir();
    Log.println(F("Test durduruldu."));
    if (!*s) return;
  }
  char* k = strtok(s, " ");
  if (!k) return;
  char* a1 = strtok(NULL, " ");
  char* a2 = strtok(NULL, " ");
  char* a3 = strtok(NULL, " ");

  if (!strcmp(k, "yardim") || !strcmp(k, "?")) yardim();
  else if (!strcmp(k, "durum")) durumYaz();
  else if (!strcmp(k, "basla")) basla();
  else if (!strcmp(k, "dur")) dur();
  else if (!strcmp(k, "hiz")) {
    hareketIptal();
    hedefHiz = a1 ? atof(a1) : 0;
    hedefDonus = a2 ? atof(a2) : 0;
    sonKomutMs = millis();
  } else if (!strcmp(k, "git")) {
    hareketBaslat(H_DUZ, a1 ? atof(a1) : A.adim_m);
  } else if (!strcmp(k, "don")) {
    hareketBaslat(H_DONUS, a1 ? atof(a1) : A.donus_der);
  } else if (!strcmp(k, "tel")) {
    telemetri = a1 ? atoi(a1) != 0 : !telemetri;
  } else if (!strcmp(k, "test")) testBasla(a1, a2, a3);
  else if (!strcmp(k, "liste")) ayarlariListele(Log);
  else if (!strcmp(k, "set")) {
    if (!a1 || !a2) Log.println(F("set <ad> <deger>"));
    else if (ayarYaz(a1, atof(a2))) Log.printf("%s = %g\n", a1, atof(a2));
    else Log.println(F("Boyle bir ayar yok. 'liste' yaz."));
  } else if (!strcmp(k, "kaydet")) {
    ayarlarKaydet();
    Log.println(F("Ayarlar kaydedildi."));
  } else if (!strcmp(k, "varsayilan")) {
    ayarlarVarsayilan();
    Log.println(F("Varsayilanlar yuklendi (kalici olmasi icin: kaydet)."));
  } else if (!strcmp(k, "i2c")) i2cTara(Log);
  else if (!strcmp(k, "eldiven")) eldivenDurum(Log);
  else if (!strcmp(k, "telefon")) telefonDurum(Log);
  else if (!strcmp(k, "guncelle")) {
    // Kablosuz güncelleme: robot/guncelle/robot_guncelle.bat gönderir
    if (!a1 || !a2) { Log.println(F("guncelle <boyut> <md5>  (bilgisayardan robot_guncelle.bat ile)")); return; }
    if (durum == DENGE) { Log.println(F("OTA HATA once robotu durdur (dur)")); return; }
    hareketIptal();
    motorDurdur();
    telemetri = false;
    Log.println(F("Kablosuz guncelleme basliyor, motorlar kapali."));
    if (!otaCalistir(Log.kaynak(), strtoul(a1, NULL, 10), a2))
      Log.println(F("Guncelleme yapilmadi, eski yazilim calisiyor."));
    sonTikUs = micros();
  }
  else if (!strcmp(k, "kalib")) {
    if (durum == DENGE) { Log.println(F("Once 'dur' yaz.")); return; }
    Log.println(F("Kipirdatma..."));
    bool ok = imuGyroKalibre(400);
    if (ok) imuBiasKaydet();
    Log.printf("Gyro sapmasi: %.3f derece/s %s\n", imuGyroBias(), ok ? "" : "(UYARI: hareket vardi)");
  } else if (!strcmp(k, "ofset")) {
    A.ofset = aci;
    Log.printf("ofset = %.2f derece (kalici olmasi icin: kaydet)\n", A.ofset);
  } else Log.println(F("Bilinmeyen komut. 'yardim' yaz."));
}

void yardim() {
  Log.println(F(
    "--- Komutlar ---\n"
    "durum                 anlik durum\n"
    "eldiven               eldiven baglantisi ve son komut\n"
    "telefon               mobil uygulama (BLE) baglantisi ve son komut\n"
    "guncelle <boyut> <md5> kablosuz guncelleme (robot_guncelle.bat kullanir)\n"
    "i2c                   I2C taramasi (IMU 0x68)\n"
    "test imu              aci okuma (one egince + olmali)\n"
    "test enk              enkoder sayimi (elle cevir)\n"
    "test pil              pil ve sarj voltaji\n"
    "test motor sol 0.2    motoru 2 s dondur (sol|sag|iki, guc -0.6..0.6)\n"
    "test olu sol [geri]   olu bolgeyi bul (ileri ya da geri yon)\n"
    "kalib                 gyro kalibrasyonu (robot hareketsiz)\n"
    "ofset                 su anki aciyi denge noktasi yap (robotu dengede tut)\n"
    "basla / dur           dengeyi baslat / motorlari durdur\n"
    "git [m]               olculu ileri/geri (varsayilan adim_m, - geri)\n"
    "don [derece]          olculu yerinde donus (+ sola, - saga)\n"
    "hiz <v> [donus]       hedef hiz (tur/s) ve donus; 1 s icinde tekrar gelmezse 0\n"
    "tel [0|1]             Seri Cizici icin telemetri (20 Hz)\n"
    "liste | set <ad> <deger> | kaydet | varsayilan\n"
    "Testler sirasinda Enter testi bitirir."));
}

void durumYaz() {
  int16_t r[7];
  imuSonHam(r);
  Log.printf("durum: %s   motor EN: %s\n", DURUM_AD[durum], motorEtkinMi() ? "acik" : "kapali");
  Log.printf("egim: %.2f (ham aci %.2f, ofset %.2f)  hiz: %.1f d/s  hedef egim: %.2f\n",
                aci - A.ofset, aci, A.ofset, aciHizi, hedefAci);
  Log.printf("teker hizi sol: %.2f  sag: %.2f tur/s   sayim sol: %ld  sag: %ld\n", vSol, vSag, (long)enkSol(), (long)enkSag());
  Log.printf("pil: %.2f V   sarj: %s (%.2f V)   IR sol: %s  sag: %s\n", pilVoltaji(), sarjda() ? "evet" : "hayir",
                sarjVoltaji(), digitalRead(PIN_IR_SOL) ? "-" : "SINYAL", digitalRead(PIN_IR_SAG) ? "-" : "SINYAL");
  Log.printf("IMU: %s (0x%02X)  okuma hatasi: %lu  dongu gecikmesi: %lu\n", imuVar ? "var" : "YOK", imuVar ? imuKimlik() : 0,
                (unsigned long)imuHata, (unsigned long)gecikme);
  eldivenDurum(Log);
  telefonDurum(Log);
}

void telemetriYaz() {
  // Arduino IDE Seri Cizici bu bicimi dogrudan cizer
  Log.printf("egim:%.2f,hedef:%.2f,u:%.3f,vsol:%.2f,vsag:%.2f\n", aci - A.ofset, hedefAci, u, vSol, vSag);
}
