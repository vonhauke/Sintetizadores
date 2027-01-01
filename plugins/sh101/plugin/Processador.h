#pragma once
#include "Mono.h"
#include "Motor.h"

class Processador : public comum::Mono<sh::Motor> {
 public:
  Processador();

 protected:
  void segura(bool v) override { motor.hold(v); }
  void roda(double v) override { motor.bender(v); }
  void rende(float* L, float* R, int n) override {         // arpejador: uma nota por semicolcheia do Live
    motor.relogio(tempo.tocando, tempo.ppq * 4, tempo.bpm / 15 / getSampleRate());
    motor.processa(L, R, n);
  }
  bool teclaSoando(int n) const override { return motor.soando(n); }
};
