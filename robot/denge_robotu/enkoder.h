// JGB37-520 hall enkoderleri, A ve B kanalının her kenarı sayılır (4x).
#pragma once
#include <Arduino.h>

void enkBaslat();
int32_t enkSol();   // ham sayım (yön işareti uygulanmamış)
int32_t enkSag();
