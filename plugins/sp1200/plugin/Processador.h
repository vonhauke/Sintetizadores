#pragma once
#include "Base.h"
#include "Motor.h"
#include "Troca.h"

class Processador : public comum::Base {
 public:
  Processador();
  void prepareToPlay(double, int) override;
  bool noTique(juce::DynamicObject&) override;
  void mensagem(const juce::var&) override;
  void janelaFechou() override;                            // sem o painel não há quem guarde as notas: para de gravar

 protected:
  void parametro(int i, float v) override;
  void evento(const Evento&) override;
  void midi(const juce::MidiMessage&) override;
  void rende(float* L, float* R, int n) override;
  bool teclaSoando(int n) const override { return n >= 36 && n < 36 + sp::NS && motor.soando(n - 36); }
  void leEstado(const juce::var&) override;                // segmentos, songs e cortes
  void leMemorias(const juce::String&) override;           // amostras dos sons

 private:
  sp::Motor motor; comum::Troca<sp::Banco> banco; comum::Troca<sp::Programa> programa; sp::Banco ultimo;   // ultimo: só a thread de mensagens
  bool dyn = true, run = true;
  // do áudio para a janela
  juce::AbstractFifo fila{256}; std::array<sp::Motor::Saida, 256> gravadas{};
  std::atomic<int> pulso{0}, parte{0}; std::atomic<bool> tocando{false}; std::atomic<float> bpm{120};
  int pulsoVisto = -1, parteVista = -1, tocandoVisto = -1; float bpmVisto = 0;
};
