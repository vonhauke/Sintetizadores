// Peças dos testes de estado: o Processador sem janela, como o Live o usa.
#pragma once
#include <initializer_list>
#include <utility>
#include "teste.h"
#include "../plugin/Base.h"
using Valores = std::initializer_list<std::pair<const char*, float>>;
inline void prepara(comum::Base& p) { p.setRateAndBufferSizeDetails(48000, 480); p.prepareToPlay(48000, 480); }   // como o Live: a taxa vem antes
inline float anda(comum::Base& p, double s, juce::MidiBuffer m = {}) {       // pico dos últimos 50 ms
  juce::AudioBuffer<float> b(2, 480); float nivel = 0; const int N = (int) (s * 100);
  for (int i = 0; i < N; i++) { b.clear(); p.processBlock(b, m); m.clear(); if (i >= N - 5) nivel = juce::jmax(nivel, b.getMagnitude(0, 480)); }
  return nivel;
}
inline juce::MidiBuffer uma(const juce::MidiMessage& m, int onde = 0) { juce::MidiBuffer b; b.addEvent(m, onde); return b; }
inline juce::MidiBuffer notaOn(int n, float v = 0.8f) { return uma(juce::MidiMessage::noteOn(1, n, v), 100); }
inline juce::MidiBuffer notaOff(int n) { return uma(juce::MidiMessage::noteOff(1, n), 7); }
inline void poe(comum::Base& p, const char* id, float v) { auto* q = p.apvts.getParameter(id); if (!q) { OK(!"parametro existe"); return; } q->setValueNotifyingHost(q->convertTo0to1(v)); }
inline float le(comum::Base& p, const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
// salva `a`, carrega em `b` e confere que tudo voltou; depois tenta estados inválidos
inline void idaEVolta(comum::Base& a, comum::Base& b) {
  // dois do mesmo plugin no projeto: criar o segundo não pode estragar os textos do primeiro
  OK(a.ficha.defs.size() == b.ficha.defs.size());
  for (size_t i = 0; i < a.ficha.defs.size(); i++) { const juce::String id(a.ficha.defs[i].id); OK(id == b.ficha.defs[i].id && a.apvts.getParameter(id) != nullptr && juce::String::fromUTF8(a.ficha.defs[i].nome) == a.apvts.getParameter(id)->getName(200)); }
  OK(a.larguraJanela <= 1300 && a.larguraJanela * a.ficha.altura / a.ficha.largura <= 720 && a.larguraJanela >= a.larguraMin());
  a.larguraJanela = a.larguraMin() + 50;
  juce::MemoryBlock salvo; a.getStateInformation(salvo); b.setStateInformation(salvo.getData(), (int) salvo.getSize());
  for (auto* q : a.getParameters()) { auto* i = dynamic_cast<juce::AudioProcessorParameterWithID*>(q); OK(i && std::abs(b.apvts.getParameter(i->paramID)->getValue() - q->getValue()) < 1e-4f); }
  OK(b.estado() == a.estado()); OK(b.memorias() == a.memorias()); OK(b.larguraJanela == a.larguraMin() + 50);
  const char lixo[] = "isto nao e um estado"; b.setStateInformation(lixo, (int) sizeof(lixo)); b.setStateInformation(nullptr, 0);
  OK(b.estado() == a.estado());
}
