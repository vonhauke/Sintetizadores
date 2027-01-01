#pragma once
#include "Mono.h"
#include "Motor.h"

class Processador : public comum::Mono<mm::Motor> {
 public:
  Processador();

 protected:
  void segura(bool v) override { motor.hold(v); }
  void roda(double v) override { motor.p.bend = v; motor.aplica(); }
  void modulacao(double v) override { motor.p.modWheel = v; motor.aplica(); }
  bool teclaSoando(int n) const override { return motor.soando(n); }
};
