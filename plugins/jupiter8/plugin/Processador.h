#pragma once
#include "Base.h"
#include "Motor.h"
#include "Teclas.h"

class Processador : public comum::Base {
 public:
  Processador();
  void prepareToPlay(double, int) override;
  void mensagem(const juce::var&) override;                // botão TUNE

 protected:
  void parametro(int i, float v) override;
  void evento(const Evento&) override;
  void midi(const juce::MidiMessage&) override;
  void rende(float* L, float* R, int n) override;
  bool teclaSoando(int n) const override { return teclas.soando(n); }

 private:
  enum { tune = primeiroLivre };
  void aplicaHold();
  jup::Motor motor; comum::Teclas<jup::Motor> teclas{motor};
  bool ligado = true, holdU = false, holdL = false, pedal = false, lfoBt = false, roda = false;
};
