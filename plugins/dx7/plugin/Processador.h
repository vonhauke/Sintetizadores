#pragma once
#include "Base.h"
#include "Motor.h"
#include "Teclas.h"

class Processador : public comum::Base {
 public:
  Processador();
  void prepareToPlay(double, int) override;

 protected:
  void parametro(int i, float v) override;
  void evento(const Evento&) override;
  void midi(const juce::MidiMessage&) override;
  void rende(float* L, float* R, int n) override { motor.processa(L, R, n); }
  bool teclaSoando(int n) const override { return teclas.soando(n); }

 private:
  void poeOl(int o) { motor.p.op[o].ol = opOn[(size_t) o] ? ol[(size_t) o] : 0; }   // operador desligado = nível 0, como na página
  void sustenta() { motor.pedal(hold || pedal); }
  dx::Motor motor; comum::Teclas<dx::Motor> teclas{motor};
  std::array<int, 6> ol{}; std::array<bool, 6> opOn{true, true, true, true, true, true}; bool hold = false, pedal = false;
};
