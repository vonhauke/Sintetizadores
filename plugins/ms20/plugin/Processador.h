#pragma once
#include "Base.h"
#include "Motor.h"
#include "Teclas.h"

class Processador : public comum::Base {
 public:
  Processador();
  void prepareToPlay(double, int) override;
  void mensagem(const juce::var&) override;                // botão momentâneo da tela

 protected:
  void parametro(int i, float v) override;
  void depoisDosParametros() override { motor.atualiza(); }
  void evento(const Evento&) override;
  void midi(const juce::MidiMessage&) override;
  void rende(float* L, float* R, int n) override;
  bool teclaSoando(int n) const override { return teclas.soando(n); }
  void leEstado(const juce::var&) override;                // cabos

 private:
  enum { botao = primeiroLivre };
  ms20::Motor motor; comum::Teclas<ms20::Motor> teclas{motor};
  std::array<std::atomic<int>, ms20::ND> cabos;            // escritos pela janela, lidos pelo áudio
};
