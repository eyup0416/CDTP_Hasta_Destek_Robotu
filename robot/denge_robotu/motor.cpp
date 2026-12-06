#include "motor.h"
#include "config.h"
#include "ayarlar.h"

// 0: sol RPWM, 1: sol LPWM, 2: sağ RPWM, 3: sağ LPWM
static const int PINLER[4] = {PIN_SOL_RPWM, PIN_SOL_LPWM, PIN_SAG_RPWM, PIN_SAG_LPWM};
static bool etkin = false;

// ESP32 Arduino çekirdeği 3.x'te LEDC API değişti; ikisi de desteklenir.
static void pwmYaz(int kanal, int duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PINLER[kanal], duty);
#else
  ledcWrite(kanal, duty);
#endif
}

void motorBaslat() {
  // Önce EN kapalı: açılışta GPIO14 kısa süre PWM üretir, motorlar dönmesin.
  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_EN, LOW);
  for (int i = 0; i < 4; i++) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(PINLER[i], PWM_FREKANS, PWM_BIT);
#else
    ledcSetup(i, PWM_FREKANS, PWM_BIT);
    ledcAttachPin(PINLER[i], i);
#endif
    pwmYaz(i, 0);
  }
}

void motorEtkin(bool acik) {
  etkin = acik;
  digitalWrite(PIN_EN, acik ? HIGH : LOW);
}

bool motorEtkinMi() { return etkin; }

static void tekMotor(int taraf, float g) {
  g = constrain(g, -1.0f, 1.0f);
  int duty = (int)(fabsf(g) * PWM_MAX + 0.5f);
  int r = 2 * taraf, l = 2 * taraf + 1;
  if (g >= 0) {
    pwmYaz(l, 0);
    pwmYaz(r, duty);
  } else {
    pwmYaz(r, 0);
    pwmYaz(l, duty);
  }
}

void motorHam(float sol, float sag) {
  tekMotor(0, sol * A.sol_motor_yon);
  tekMotor(1, sag * A.sag_motor_yon);
}

// Küçük komutları motorun gerçekten döndüğü güce taşır.
static float oluBolge(float x, float ileri, float geri) {
  float m = fabsf(x);
  if (m < 0.002f) return 0.0f;
  float olu = x > 0 ? ileri : geri;
  m = olu + (1.0f - olu) * fminf(m, 1.0f);
  return x > 0 ? m : -m;
}

void motorSur(float sol, float sag) {
  motorHam(oluBolge(sol, A.olu_sol, A.olu_sol_g), oluBolge(sag, A.olu_sag, A.olu_sag_g));
}

void motorDurdur() {
  motorHam(0, 0);
  motorEtkin(false);
}
