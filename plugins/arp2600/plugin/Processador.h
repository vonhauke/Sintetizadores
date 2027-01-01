#pragma once
#include "Base.h"
#include "Motor.h"
#include "Teclas.h"

class Processador : public comum::Base {
 public:
  Processador();
  void prepareToPlay(double, int) override;
  void mensagem(const juce::var&) override;                // MANUAL START

 protected:
  void parametro(int i, float v) override;
  void depoisDosParametros() override;
  void evento(const Evento&) override;
  void midi(const juce::MidiMessage&) override;
  void rende(float* L, float* R, int n) override;
  bool teclaSoando(int n) const override { return teclas.soando(n); }
  void leEstado(const juce::var&) override;                // cabos

 private:
  enum { manual = primeiroLivre };
  arp::Motor motor; comum::Teclas<arp::Motor> teclas{motor};
  std::array<std::atomic<int>, arp::E::N> cabos;           // escritos pela janela, lidos pelo áudio
  std::vector<double arp::Parametros::*> campos;           // um por parâmetro; nulo nas chaves que não são do motor
  // os três knobs do teclado têm uma chave: desligada, vale o valor calibrado de fábrica
  double tune = 0, porta = 0, interval = 1; bool tuneOn = true, portaOn = true, intervalOn = true, ligado = true;
  double ganho = 1, kGanho = 0.01;
};
