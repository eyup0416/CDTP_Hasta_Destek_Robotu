#include "telefon.h"
#include "config.h"
#include "GloveBytes.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>

// GATT UUID'leri (uygulama.md 3). Uygulama robotu bunlarla bulur, değiştirme.
static const char* SERVIS_UUID = "4570ee76-5ea5-486a-ad35-cd09392491e3";
static const char* TELEMETRI_UUID = "dabc6282-5172-4642-8892-62566ad0398d";
static const char* KOMUT_UUID = "10ec17bd-3022-4505-b2fc-cd96074c5ab2";
static const char* OLAY_UUID = "e63e1144-590d-4fda-af13-7deeb964aeef";

static const uint32_t TELEMETRI_ARALIGI_MS = 1000;  // şartname Ö4.1: 1 Hz

static BLEServer* sunucu = nullptr;
static BLECharacteristic* telemetriK = nullptr;
static BLECharacteristic* komutK = nullptr;
static BLECharacteristic* olayK = nullptr;
static void (*komutFn)(uint8_t) = nullptr;

// BLE görevi -> ana döngü komut kuyruğu
static QueueHandle_t kuyruk = nullptr;
// Ana döngü -> gönderim görevi: komut olayı paketleri. BLE gönderimi (setValue/notify) ana döngüyü
// bekletebildiği için (denge döngüsünde saniyede bir takılma = ileri-geri salınım) ayrı görevde yapılır.
static QueueHandle_t olayKuyrugu = nullptr;
static portMUX_TYPE telKilit = portMUX_INITIALIZER_UNLOCKED;

// BLE görevinde yazılır, telefonGuncelle() içinde okunur
static volatile bool bagli = false;
static volatile bool koptu = false;

// Telemetri alanları (ana döngüde yazılır)
static uint8_t sira = 0;
static uint8_t pilYuzde = 0;
static uint8_t bayraklar = 0;
static int16_t egimCderece = 0;
static uint16_t pilMv = 0;

static uint8_t komutSira = 0;
static bool telefonHarekette = false;  // telefonun son uygulanan komutu hareket mi (kopmada DUR için)
static uint8_t sonKomut = 0, sonKaynak = 0, sonSonuc = 0;
static uint32_t olaySayisi = 0, gelenKomut = 0, baglantiSayisi = 0;
static bool hazir = false;

static void u16Yaz(uint8_t* p, uint16_t v) {
  p[0] = v & 0xFF;
  p[1] = v >> 8;
}

static void u32Yaz(uint8_t* p, uint32_t v) {
  p[0] = v & 0xFF;
  p[1] = (v >> 8) & 0xFF;
  p[2] = (v >> 16) & 0xFF;
  p[3] = (v >> 24) & 0xFF;
}

class SunucuCb : public BLEServerCallbacks {
  void onConnect(BLEServer* s, esp_ble_gatts_cb_param_t* p) override {
    bagli = true;
    baglantiSayisi++;
    // Bağlantı aralığı 30–60 ms (1.25 ms birim), kopma süresi 2 s (10 ms birim).
    // Şartname Ö4.1: kopma 2 s içinde fark edilmeli (uygulama.md 3.4).
    s->updateConnParams(p->connect.remote_bda, 24, 48, 0, 200);
  }
  void onDisconnect(BLEServer* s) override {
    bagli = false;
    koptu = true;  // reklam ve DUR telefonGuncelle() içinde
  }
};

class KomutCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* k) override {
    if (k->getLength() < 1 || kuyruk == nullptr) return;
    uint8_t komut = k->getData()[0];
    xQueueSend(kuyruk, &komut, 0);  // kısa tut: sadece kuyruğa at
  }
};

static SunucuCb sunucuCb;
static KomutCb komutCb;

static void telemetriPaketi(uint8_t* p) {
  p[0] = PROTOKOL_SURUMU;
  p[1] = sira;
  p[2] = pilYuzde;
  p[3] = bayraklar;
  u16Yaz(p + 4, static_cast<uint16_t>(egimCderece));
  u16Yaz(p + 6, pilMv);
  u32Yaz(p + 8, millis());
}

static void telemetriGonder() {
  uint8_t p[12];
  portENTER_CRITICAL(&telKilit);
  sira++;
  telemetriPaketi(p);
  portEXIT_CRITICAL(&telKilit);
  telemetriK->setValue(p, sizeof(p));
  if (bagli) telemetriK->notify();
}

// Gönderim görevi (çekirdek 0, düşük öncelik): komut olaylarını hemen, telemetriyi 1 Hz gönderir.
static void gonderimGorevi(void*) {
  uint32_t sonTel = millis();
  for (;;) {
    uint32_t simdi = millis();
    uint32_t bekle = (simdi - sonTel >= TELEMETRI_ARALIGI_MS) ? 0 : TELEMETRI_ARALIGI_MS - (simdi - sonTel);
    uint8_t olay[10];
    if (xQueueReceive(olayKuyrugu, olay, pdMS_TO_TICKS(bekle)) == pdTRUE) {
      olayK->setValue(olay, sizeof(olay));
      if (bagli) olayK->notify();
    }
    if (millis() - sonTel >= TELEMETRI_ARALIGI_MS) {
      sonTel = millis();
      telemetriGonder();
    }
  }
}

bool telefonBaslat(const char* ad) {
  kuyruk = xQueueCreate(8, sizeof(uint8_t));
  olayKuyrugu = xQueueCreate(8, 10);
  if (kuyruk == nullptr || olayKuyrugu == nullptr) return false;

  // Cihaz adı Bluetooth seri portla ortak: BT_ADI verilir ki bilgisayarda "CDTP_Denge" görünmeye devam etsin.
  // Uygulamanın aradığı ad (ad) aşağıda tarama cevabına ayrıca yazılır.
  BLEDevice::init(BT_ADI);
  BLEDevice::setPower(ESP_PWR_LVL_P9);  // +9 dBm

  sunucu = BLEDevice::createServer();
  if (sunucu == nullptr) return false;
  sunucu->setCallbacks(&sunucuCb);

  BLEService* servis = sunucu->createService(SERVIS_UUID);
  telemetriK = servis->createCharacteristic(TELEMETRI_UUID,
                                            BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  komutK = servis->createCharacteristic(KOMUT_UUID, BLECharacteristic::PROPERTY_WRITE);
  olayK = servis->createCharacteristic(OLAY_UUID, BLECharacteristic::PROPERTY_NOTIFY);
  telemetriK->addDescriptor(new BLE2902());  // notify izni için (Bluedroid kendisi eklemez)
  olayK->addDescriptor(new BLE2902());
  komutK->setCallbacks(&komutCb);

  uint8_t p[12];
  telemetriPaketi(p);
  telemetriK->setValue(p, sizeof(p));
  servis->start();

  // 128 bit UUID + bayraklar reklam paketine (21 bayt), ad tarama cevabına gider (31 bayt sınırı).
  BLEAdvertisementData reklam, cevap;
  reklam.setFlags(ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT);
  reklam.setCompleteServices(BLEUUID(SERVIS_UUID));
  cevap.setName(ad);
  BLEAdvertising* rek = BLEDevice::getAdvertising();
  rek->setAdvertisementData(reklam);
  rek->setScanResponseData(cevap);
  rek->start();
  xTaskCreatePinnedToCore(gonderimGorevi, "ble_gonder", 4096, nullptr, 1, nullptr, 0);
  hazir = true;
  return true;
}

void telefonTelemetri(uint8_t yuzde, bool sarjda, int16_t egim, uint16_t mv, bool motorAcik, bool hata) {
  portENTER_CRITICAL(&telKilit);
  pilYuzde = yuzde > 100 ? 100 : yuzde;
  bayraklar = (sarjda ? 0x01 : 0) | (motorAcik ? 0x02 : 0) | (hata ? 0x04 : 0);
  egimCderece = egim;
  pilMv = mv;
  portEXIT_CRITICAL(&telKilit);
}

void telefonKomutFonksiyonu(void (*fn)(uint8_t komut)) { komutFn = fn; }

void telefonKomutOlayi(uint8_t komut, uint8_t kaynak, uint8_t sonuc, uint16_t eldivenGecikmeMs) {
  if (kaynak == KAYNAK_TELEFON && sonuc == SONUC_UYGULANDI) {
    telefonHarekette = komut != static_cast<uint8_t>(Command::Stop);
  } else if (kaynak == KAYNAK_ELDIVEN && sonuc == SONUC_UYGULANDI) {
    telefonHarekette = false;  // eldiven komutu telefonunkinin yerine geçti
  }
  sonKomut = komut;
  sonKaynak = kaynak;
  sonSonuc = sonuc;
  olaySayisi++;
  if (olayKuyrugu == nullptr) return;
  uint8_t p[10];
  p[0] = ++komutSira;
  p[1] = komut;
  p[2] = kaynak;
  p[3] = sonuc;
  u16Yaz(p + 4, kaynak == KAYNAK_TELEFON ? GECIKME_BILINMIYOR : eldivenGecikmeMs);
  u32Yaz(p + 6, millis());
  xQueueSend(olayKuyrugu, p, 0);  // gönderim görevi yollar; ana döngü beklemez
}

bool telefonBagli() { return bagli; }

void telefonGuncelle() {
  if (!hazir) return;

  // Telefondan gelen komutlar (ana döngüde işlenir)
  uint8_t komut;
  while (xQueueReceive(kuyruk, &komut, 0) == pdTRUE) {
    gelenKomut++;
    if (komut > static_cast<uint8_t>(Command::Right)) {
      telefonKomutOlayi(komut, KAYNAK_TELEFON, SONUC_GECERSIZ);
    } else if (komutFn != nullptr) {
      komutFn(komut);
    }
  }

  // Bağlantı koptu: yeniden reklam; telefonun son komutu hareketse güvenlik için DUR
  if (koptu) {
    koptu = false;
    BLEDevice::startAdvertising();
    if (telefonHarekette) {
      telefonHarekette = false;
      if (komutFn != nullptr) komutFn(static_cast<uint8_t>(Command::Stop));
    }
  }

  // Telemetri gönderimi gonderimGorevi'nde (ana döngüyü bekletmesin diye)
}

static const char* kaynakAdi(uint8_t k) { return k == KAYNAK_TELEFON ? "telefon" : "eldiven"; }
static const char* sonucAdi(uint8_t s) {
  return s == SONUC_UYGULANDI ? "uygulandi" : s == SONUC_GECERSIZ ? "gecersiz" : "reddedildi";
}

void telefonDurum(Stream& s) {
  s.printf("Telefon (BLE): %s, %s, %lu baglanti, %lu komut geldi\n", hazir ? "acik" : "KAPALI",
           bagli ? "BAGLI" : "bagli degil", (unsigned long)baglantiSayisi, (unsigned long)gelenKomut);
  if (olaySayisi == 0) return;
  s.printf("Son komut olayi: %s (%u), kaynak %s, %s\n",
           sonKomut <= static_cast<uint8_t>(Command::Right) ? commandText(static_cast<Command>(sonKomut)) : "?",
           sonKomut, kaynakAdi(sonKaynak), sonucAdi(sonSonuc));
}
