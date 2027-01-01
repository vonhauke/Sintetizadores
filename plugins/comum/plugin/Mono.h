// O que têm em comum os plugins de uma voz só feitos com Nos.h: parâmetros com o nome dos campos do motor, notas, roda, pedal e pânico.
#pragma once
#include <vector>
#include "Base.h"
#include "../Teclas.h"

namespace comum {

template <class Motor>
class Mono : public Base {
 public:
  template <class Campo> Mono(Ficha f, Campo campo) : Base(std::move(f)) { for (auto& d : ficha.defs) campos.push_back(campo(d.id)); }
  void prepareToPlay(double taxa, int) override { teclas.zera(); motor.prepara(taxa); }

 protected:
  void parametro(int i, float v) override { if (const auto c = campos[(size_t) i]) motor.p.*c = (double) v; else if (juce::String(ficha.defs[(size_t) i].id) == "hold") { botao = v > 0.5f; segura(botao || pedal); } }
  void depoisDosParametros() override { motor.aplica(); }
  void evento(const Evento& e) override { if (e.tipo == panico) teclas.soltaTudo(); else if (e.tipo == on) teclas.notaOn((int) e.v, e.vel); else if (e.tipo == off) teclas.notaOff((int) e.v); }
  void midi(const juce::MidiMessage& m) override {
    if (m.isNoteOn()) teclas.notaOn(m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff()) teclas.notaOff(m.getNoteNumber());
    else if (m.isPitchWheel()) roda((m.getPitchWheelValue() - 8192) / 8192.0);
    else if (m.isController()) {
      const int c = m.getControllerNumber(), v = m.getControllerValue();
      if (c == 1) modulacao(v / 127.0); else if (c == 64) { pedal = v >= 64; segura(botao || pedal); } else if (c == 120 || c >= 123) teclas.soltaTudo();
    }
  }
  void rende(float* L, float* R, int n) override { motor.processa(L, R, n); }
  bool teclaSoando(int n) const override { return teclas.soando(n); }
  virtual void segura(bool) {}
  virtual void roda(double) {}
  virtual void modulacao(double) {}
  Motor motor; Teclas<Motor> teclas{motor};

 private:
  std::vector<double Motor::Ajustes::*> campos; bool botao = false, pedal = false;
};

}  // namespace comum
