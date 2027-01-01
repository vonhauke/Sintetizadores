#pragma once
#include "Base.h"
#include "Motor.h"

class Processador : public comum::Base {
 public:
  Processador();
  void prepareToPlay(double taxa, int) override { motor.prepara(taxa); }
  bool noTique(juce::DynamicObject&) override;
  void mensagem(const juce::var&) override;
  bt::Motor motor;

 protected:
  void parametro(int i, float v) override;
  void evento(const Evento&) override;
  void midi(const juce::MidiMessage&) override;
  void rende(float* L, float* R, int n) override;
  bool teclaSoando(int n) const override { return motor.soando(n); }   // aqui "tecla" é a peça da máquina escolhida
  void leEstado(const juce::var&) override;                // batidas, mute e solo

 private:
  struct Onde { uint8_t m, s, c; }; std::vector<Onde> onde; bool run = true;
  std::atomic<int> passo{0}; std::atomic<bool> tocando{false}; std::atomic<float> bpm{120};
  int passoVisto = -1, tocandoVisto = -1; float bpmVisto = 0;
};
