// Pil voltajı (VN) ve şarj algılama (VP)
#pragma once
#include <Arduino.h>

void gucBaslat();
void gucGuncelle();          // 50 Hz çağrılır
float pilVoltaji();          // V, filtreli
float sarjVoltaji();         // V, pogo pindeki (yaklaşık, ADC doyar)
bool sarjda();
float voltajKatsayisi();     // PWM çarpanı: 12 V / pil voltajı
