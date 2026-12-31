// Processador sem janela: valores iniciais, estado salvo, MIDI e sequenciador com o transporte do host.
#include <cstdio>
#include "../plugin/Processador.h"
static int falhas = 0;
#define OK(c) do { if (!(c)) { falhas++; std::printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)

struct Host : juce::AudioPlayHead {
  bool tocando = false; double ppq = 0;
  juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(120.0); i.setPpqPosition(ppq); i.setIsPlaying(tocando); return i; }
};
static float anda(Processador& p, Host& h, double s, juce::MidiBuffer m = {}) {
  juce::AudioBuffer<float> b(2, 480); float nivel = 0; const int N = (int) (s * 100);
  for (int i = 0; i < N; i++) { b.clear(); p.processBlock(b, m); m.clear(); if (h.tocando) h.ppq += 0.02; if (i >= N - 5) nivel = juce::jmax(nivel, b.getMagnitude(0, 480)); }
  return nivel;
}
static void poe(Processador& p, const char* id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }

int main() {
  const juce::ScopedJuceInitialiser_GUI ini;
  Host h; Processador a; a.setPlayHead(&h); a.prepareToPlay(48000, 480);
  OK(a.apvts.getRawParameterValue("vcaLevel")->load() == 108.0f);
  OK(anda(a, h, 0.2) < 1e-3f);                              // só o chiado do chorus
  juce::MidiBuffer on; on.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 100); OK(anda(a, h, 0.3, on) > 0.01f); OK((a.soando[0].load() >> 60 & 1) == 1);
  juce::MidiBuffer off; off.addEvent(juce::MidiMessage::noteOff(1, 60), 7); OK(anda(a, h, 3, off) < 1e-3f);

  // canal MIDI escolhido no painel
  a.guardaEstado(R"({"canal":5,"seq":{"bpm":90,"passos":[{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"},{"n":40,"m":"n"}]}})");
  OK(anda(a, h, 0.3, on) < 1e-3f);

  for (auto [k, v] : std::initializer_list<std::pair<const char*, float>>{{"vcfFreq", 99.0f}, {"chorus", 2.0f}, {"volume", 6.3f}, {"transpose", -5.0f}, {"seq", 1.0f}, {"pulse", 1.0f}}) poe(a, k, v);
  a.guardaMemorias("[\"abc\"]"); a.larguraJanela = 900;
  juce::MemoryBlock salvo; a.getStateInformation(salvo);
  Processador b; Host hb; b.setPlayHead(&hb); b.setStateInformation(salvo.getData(), (int) salvo.getSize()); b.prepareToPlay(48000, 480);
  for (auto* q : a.getParameters()) { auto* i = dynamic_cast<juce::AudioProcessorParameterWithID*>(q); OK(i && std::abs(b.apvts.getParameter(i->paramID)->getValue() - q->getValue()) < 1e-4f); }
  OK(b.estado() == a.estado()); OK(b.memorias() == "[\"abc\"]"); OK(b.larguraJanela == 900);

  OK(anda(b, hb, 0.5) < 1e-3f);                             // Play salvo no projeto não dispara com o host parado
  hb.tocando = true; OK(anda(b, hb, 0.5) > 0.01f); OK(b.passoAtual >= 0);
  hb.tocando = false; anda(b, hb, 3); OK(anda(b, hb, 0.1) < 1e-3f); OK(b.passoAtual == -1);

#if !JUCE_LINUX                                           // no Linux a janela web precisa do programa completo
  { const std::unique_ptr<juce::AudioProcessorEditor> e(b.createEditor()); OK(e->getWidth() == 900); }   // a janela volta no tamanho salvo
#endif

  // estado inválido não muda nada
  const char lixo[] = "isto nao e um estado"; b.setStateInformation(lixo, (int) sizeof(lixo)); b.setStateInformation(nullptr, 0); OK(b.apvts.getRawParameterValue("vcfFreq")->load() == 99.0f);
  b.guardaEstado("{quebrado"); OK(anda(b, hb, 0.1) < 1e-3f);
  std::printf(falhas ? "%d falha(s)\n" : "estado: tudo certo\n", falhas); return falhas ? 1 : 0;
}
