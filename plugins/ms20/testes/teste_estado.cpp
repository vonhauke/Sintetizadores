// Processador sem janela: valores iniciais, cabos e estado salvo no projeto, MIDI.
#include <cstdio>
#include "../plugin/Processador.h"
static int falhas = 0;
#define OK(c) do { if (!(c)) { falhas++; std::printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)

static float anda(Processador& p, double s, juce::MidiBuffer m = {}) {
  juce::AudioBuffer<float> b(2, 480); float nivel = 0; const int N = (int) (s * 100);
  for (int i = 0; i < N; i++) { b.clear(); p.processBlock(b, m); m.clear(); if (i >= N - 5) nivel = juce::jmax(nivel, b.getMagnitude(0, 480)); }
  return nivel;
}
static void poe(Processador& p, const char* id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }

int main() {
  const juce::ScopedJuceInitialiser_GUI ini;
  Processador a; a.prepareToPlay(48000, 480);
  OK(std::abs(a.apvts.getRawParameterValue("lpCut")->load() - 4.5f) < 1e-4f);
  OK(anda(a, 0.2) < 1e-4f);
  juce::MidiBuffer on; on.addEvent(juce::MidiMessage::noteOn(1, 48, 0.8f), 100); OK(anda(a, 0.5, on) > 0.05f); OK((a.soando[0].load() >> 48 & 1) == 1);
  juce::MidiBuffer off; off.addEvent(juce::MidiMessage::noteOff(1, 48), 7); OK(anda(a, 3, off) < 1e-3f);

  // cabo: a roda no INITIAL GAIN abre o som sem tecla; o pitch bend move a roda
  juce::MidiBuffer bend; bend.addEvent(juce::MidiMessage::pitchWheel(1, 16383), 0);
  OK(anda(a, 0.3, bend) < 1e-3f);
  a.guardaEstado(R"({"cabos":{"initGain":"roda","lixo":"roda","total":"naoexiste"}})");
  OK(anda(a, 0.3) > 0.05f);
  bend.clear(); bend.addEvent(juce::MidiMessage::pitchWheel(1, 8192), 0); OK(anda(a, 0.3, bend) < 1e-3f);

  for (auto [k, v] : std::initializer_list<std::pair<const char*, float>>{{"lpCut", 7.3f}, {"vco2Wave", 3.0f}, {"pitch", -2.4f}, {"roda", 0.55f}, {"hold", 1.0f}}) poe(a, k, v);
  a.larguraJanela = 900;
  juce::MemoryBlock salvo; a.getStateInformation(salvo);
  Processador b; b.setStateInformation(salvo.getData(), (int) salvo.getSize()); b.prepareToPlay(48000, 480);
  for (auto* q : a.getParameters()) { auto* i = dynamic_cast<juce::AudioProcessorParameterWithID*>(q); OK(i && std::abs(b.apvts.getParameter(i->paramID)->getValue() - q->getValue()) < 1e-4f); }
  OK(b.estado() == a.estado()); OK(b.larguraJanela == 900);
  OK(anda(b, 0.3) > 0.02f);                                // cabo e roda voltaram: soa sem tecla

  // carregar um projeto sem cabos tira os que havia
  Processador vazio; juce::MemoryBlock mv; vazio.getStateInformation(mv); b.setStateInformation(mv.getData(), (int) mv.getSize()); poe(b, "roda", 1); OK(anda(b, 0.3) < 1e-3f);

  // estado inválido não muda nada
  poe(b, "lpCut", 9); const char lixo[] = "isto nao e um estado"; b.setStateInformation(lixo, (int) sizeof(lixo)); b.setStateInformation(nullptr, 0); OK(std::abs(b.apvts.getRawParameterValue("lpCut")->load() - 9.0f) < 1e-4f);
  b.guardaEstado("{quebrado"); OK(anda(b, 0.1) < 1e-3f);
  std::printf(falhas ? "%d falha(s)\n" : "estado: tudo certo\n", falhas); return falhas ? 1 : 0;
}
