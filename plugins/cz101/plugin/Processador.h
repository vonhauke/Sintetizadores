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
  void rende(float* L, float* R, int n) override;
  bool teclaSoando(int n) const override { return teclas.soando(n); }
  void leEstado(const juce::var&) override;                // segundo timbre do TONE MIX

 private:
  cz::Motor motor; comum::Teclas<cz::Motor> teclas{motor};
  std::array<std::atomic<int>, cz::NT> tom2;               // escrito pela janela, lido pelo áudio
  bool ligado = true;
};
