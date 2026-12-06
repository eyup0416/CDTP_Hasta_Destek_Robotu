// BTS7960 x 2. Güç -1..1: + ileri, - geri (yön işaretleri ayarlardan).
#pragma once
#include <Arduino.h>

void motorBaslat();
void motorEtkin(bool acik);              // EN pini (acil stop bunun önünde seri)
bool motorEtkinMi();
void motorHam(float sol, float sag);     // ölü bölge telafisi YOK (testler için)
void motorSur(float sol, float sag);     // ölü bölge telafisi VAR (denge için)
void motorDurdur();                      // güç 0 + EN kapalı
