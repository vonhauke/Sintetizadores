#pragma once
#include "Base.h"
#include "Motor.h"
#include "Teclas.h"

class Processador : public comum::Base {
 public:
  Processador();
  void prepareToPlay(double, int) override;
  void mensagem(const juce::var&) override;                // alavanca da tela

 protected:
  void parametro(int i, float v) override;
  void depoisDosParametros() override { motor.atualiza(); }
  void evento(const Evento&) override;
  void midi(const juce::MidiMessage&) override;
  void rende(float* L, float* R, int n) override { motor.processa(L, R, n); }
  bool teclaSoando(int n) const override { return teclas.soando(n); }
  void leEstado(const juce::var& v) override { canal = juce::jlimit(0, 16, (int) v.getProperty("canal", 0)); }

 private:
  enum { bend = primeiroLivre, trig };
  m106::Motor motor; comum::Teclas<m106::Motor> teclas{motor};
  std::atomic<int> canal{0};
};
