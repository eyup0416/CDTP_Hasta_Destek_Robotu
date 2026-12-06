#include "guc.h"
#include "config.h"

static float vPil = 0, vSarj = 0;

static float olc(int pin, float bolucu) {
  return analogReadMilliVolts(pin) / 1000.0f * bolucu;
}

void gucBaslat() {
  pinMode(PIN_PIL, INPUT);
  pinMode(PIN_SARJ, INPUT);
  vPil = olc(PIN_PIL, PIL_BOLUCU);
  vSarj = olc(PIN_SARJ, SARJ_BOLUCU);
}

void gucGuncelle() {
  vPil += 0.05f * (olc(PIN_PIL, PIL_BOLUCU) - vPil);
  vSarj += 0.2f * (olc(PIN_SARJ, SARJ_BOLUCU) - vSarj);
}

float pilVoltaji() { return vPil; }
float sarjVoltaji() { return vSarj; }
bool sarjda() { return vSarj > SARJ_ESIGI; }

// Sadece USB ile çalışırken (pil ölçümü anlamsız) çarpan 1 kalır.
float voltajKatsayisi() {
  if (vPil < 8.0f || vPil > 13.5f) return 1.0f;
  return NOMINAL_VOLTAJ / vPil;
}
