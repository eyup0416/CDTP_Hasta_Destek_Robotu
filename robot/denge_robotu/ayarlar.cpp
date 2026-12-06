#include "ayarlar.h"
#include <Preferences.h>

Ayarlar A;

struct AyarTanim {
  const char* ad;      // NVS anahtarı da bu (en fazla 15 karakter)
  float* deger;
  float varsayilan;
  const char* aciklama;
};

// Kazançlar ve ölü bölgeler robotta denenerek bulundu (06.12.2026, sağ teker sıkıldıktan sonra).
// Yön işaretleri, ölü bölge, enk_tur ve imu_eksen robotta ölçüldü (05.12.2026).
static const AyarTanim TABLO[] = {
  {"kp", &A.kp, 0.18f, "aci P (derece basina guc)"},
  {"ki", &A.ki, 0.2f, "aci I"},
  {"kd", &A.kd, 0.0015f, "aci D (derece/s basina guc)"},
  {"vkp", &A.vkp, 4.0f, "hiz P (tur/s basina derece)"},
  {"vki", &A.vki, 1.0f, "hiz I"},
  {"vff", &A.vff, 3.0f, "ileri besleme: hiz basina egim (derece / tur/s)"},
  {"tkp", &A.tkp, 0.05f, "yon P"},
  {"tki", &A.tki, 0.1f, "yon I"},
  {"alfa", &A.alfa, 0.98f, "tumleyici filtre"},
  {"ofset", &A.ofset, -0.2f, "denge noktasi acisi (derece)"},
  {"max_egim", &A.max_egim, 8.0f, "hiz dongusunun en buyuk hedef egimi (derece)"},
  {"olu_sol", &A.olu_sol, 0.074f, "sol motor olu bolge, ileri (0..1)"},
  {"olu_sag", &A.olu_sag, 0.054f, "sag motor olu bolge, ileri (0..1)"},
  {"olu_sol_g", &A.olu_sol_g, 0.074f, "sol motor olu bolge, geri (0..1)"},
  {"olu_sag_g", &A.olu_sag_g, 0.066f, "sag motor olu bolge, geri (0..1)"},
  {"enk_tur", &A.enk_tur, 4117.0f, "tekerlek turu basina sayim (olculdu)"},
  {"el_hiz", &A.el_hiz, 0.5f, "eldiven en buyuk ileri/geri hizi (tur/s)"},
  {"el_donus", &A.el_donus, 0.4f, "eldiven en buyuk donus (tur/s fark)"},
  {"el_mod", &A.el_mod, 1.0f, "1: olculu hareket (0.5 m / 90 der), 0: surekli"},
  {"adim_m", &A.adim_m, 0.5f, "ileri/geri komutu mesafesi (m)"},
  {"donus_der", &A.donus_der, 90.0f, "sola/saga komutu donus acisi (derece)"},
  {"teker_cap", &A.teker_cap, 0.12f, "teker capi (m), olculdu 120 mm"},
  {"iz", &A.iz, 0.24f, "iki teker arasi mesafe (m), olculdu 240 mm"},
  {"yavas_ivme", &A.yavas_ivme, 1.0f, "hedefe yaklasirken yavaslama (tur/s2)"},
  {"imu_eksen", &A.imu_eksen, 1.0f, "ileri bakan IMU ekseni (0: X, 1: Y)"},
  {"imu_yon", &A.imu_yon, 1.0f, "one egilince aci + olmali (+1/-1)"},
  {"sol_motor_yon", &A.sol_motor_yon, -1.0f, "+ gucte sol teker ileri (+1/-1)"},
  {"sag_motor_yon", &A.sag_motor_yon, 1.0f, "+ gucte sag teker ileri (+1/-1)"},
  {"sol_enk_yon", &A.sol_enk_yon, -1.0f, "ileri donuste sol sayim + (+1/-1)"},
  {"sag_enk_yon", &A.sag_enk_yon, 1.0f, "ileri donuste sag sayim + (+1/-1)"},
};
static const int ADET = sizeof(TABLO) / sizeof(TABLO[0]);
static const char* NS = "denge";

void ayarlarVarsayilan() {
  for (int i = 0; i < ADET; i++) *TABLO[i].deger = TABLO[i].varsayilan;
}

void ayarlarYukle() {
  ayarlarVarsayilan();
  Preferences p;
  if (!p.begin(NS, true)) return;  // hiç kaydedilmemiş: varsayılanlar kalır
  for (int i = 0; i < ADET; i++) {
    if (p.isKey(TABLO[i].ad)) *TABLO[i].deger = p.getFloat(TABLO[i].ad, TABLO[i].varsayilan);
  }
  p.end();
}

void ayarlarKaydet() {
  Preferences p;
  p.begin(NS, false);
  for (int i = 0; i < ADET; i++) p.putFloat(TABLO[i].ad, *TABLO[i].deger);
  p.end();
}

bool ayarYaz(const char* ad, float deger) {
  for (int i = 0; i < ADET; i++) {
    if (strcmp(ad, TABLO[i].ad) == 0) {
      *TABLO[i].deger = deger;
      return true;
    }
  }
  return false;
}

void ayarlariListele(Stream& s) {
  for (int i = 0; i < ADET; i++) {
    s.printf("  %-14s = %-10.5g // %s\n", TABLO[i].ad, *TABLO[i].deger, TABLO[i].aciklama);
  }
}
