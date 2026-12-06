#include "enkoder.h"
#include "config.h"

struct Enkoder {
  int pinA, pinB;
  volatile int32_t sayac;
  volatile uint8_t durum;
};

static Enkoder sol = {PIN_SOL_ENK_A, PIN_SOL_ENK_B, 0, 0};
static Enkoder sag = {PIN_SAG_ENK_A, PIN_SAG_ENK_B, 0, 0};

// İndeks: (önceki AB << 2) | yeni AB. Geçersiz geçişler 0.
static const int8_t GECIS[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

static void IRAM_ATTR enkISR(void* arg) {
  Enkoder* e = (Enkoder*)arg;
  uint8_t ab = (digitalRead(e->pinA) << 1) | digitalRead(e->pinB);
  e->durum = ((e->durum << 2) | ab) & 0x0F;
  e->sayac += GECIS[e->durum];
}

static void kur(Enkoder& e) {
  pinMode(e.pinA, INPUT_PULLUP);
  pinMode(e.pinB, INPUT_PULLUP);
  e.durum = (digitalRead(e.pinA) << 1) | digitalRead(e.pinB);
  attachInterruptArg(digitalPinToInterrupt(e.pinA), enkISR, &e, CHANGE);
  attachInterruptArg(digitalPinToInterrupt(e.pinB), enkISR, &e, CHANGE);
}

void enkBaslat() {
  kur(sol);
  kur(sag);
}

int32_t enkSol() { return sol.sayac; }
int32_t enkSag() { return sag.sayac; }
