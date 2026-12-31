// Processador sem janela: valores iniciais, estado salvo, MIDI e projetos da primeira versão, que tinham sequenciador.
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
  OK(a.apvts.getRawParameterValue("vcaLevel")->load() == 108.0f);
  OK(anda(a, 0.2) < 1e-3f);                              // só o chiado do chorus
  juce::MidiBuffer on; on.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 100); OK(anda(a, 0.3, on) > 0.01f); OK((a.soando[0].load() >> 60 & 1) == 1);
  juce::MidiBuffer off; off.addEvent(juce::MidiMessage::noteOff(1, 60), 7); OK(anda(a, 3, off) < 1e-3f);

  // canal MIDI escolhido no painel
  a.guardaEstado(R"({"canal":5})");
  OK(anda(a, 0.3, on) < 1e-3f);

  for (auto [k, v] : std::initializer_list<std::pair<const char*, float>>{{"vcfFreq", 99.0f}, {"chorus", 2.0f}, {"volume", 6.3f}, {"transpose", -5.0f}, {"pulse", 1.0f}}) poe(a, k, v);
  a.guardaMemorias("[\"abc\"]"); a.larguraJanela = 900;
  juce::MemoryBlock salvo; a.getStateInformation(salvo);
  Processador b; b.setStateInformation(salvo.getData(), (int) salvo.getSize()); b.prepareToPlay(48000, 480);
  for (auto* q : a.getParameters()) { auto* i = dynamic_cast<juce::AudioProcessorParameterWithID*>(q); OK(i && std::abs(b.apvts.getParameter(i->paramID)->getValue() - q->getValue()) < 1e-4f); }
  OK(b.estado() == a.estado()); OK(b.memorias() == "[\"abc\"]"); OK(b.larguraJanela == 900);

  // projeto salvo pela primeira versão, com o sequenciador tocando: abre com os controles certos e em silêncio
  auto velho = juce::ValueTree("Monza106"); for (auto [k, v] : std::initializer_list<std::pair<const char*, double>>{{"seq", 1.0}, {"vcfFreq", 42.0}}) velho.appendChild(juce::ValueTree("PARAM", {{"id", k}, {"value", v}}), nullptr);
  velho.setProperty("estado", R"({"canal":3,"seq":{"bpm":90,"passos":[{"n":40,"m":"n"}]}})", nullptr);
  juce::MemoryBlock mv; juce::AudioProcessor::copyXmlToBinary(*velho.createXml(), mv);
  { Processador c; c.setStateInformation(mv.getData(), (int) mv.getSize()); c.prepareToPlay(48000, 480); OK(std::abs(c.apvts.getRawParameterValue("vcfFreq")->load() - 42.0f) < 1e-3f); OK(anda(c, 1) < 1e-3f); }

#if !JUCE_LINUX                                           // no Linux a janela web precisa do programa completo
  { const std::unique_ptr<juce::AudioProcessorEditor> e(b.createEditor()); OK(e->getWidth() == 900); }   // a janela volta no tamanho salvo
#endif

  // estado inválido não muda nada
  const char lixo[] = "isto nao e um estado"; b.setStateInformation(lixo, (int) sizeof(lixo)); b.setStateInformation(nullptr, 0); OK(b.apvts.getRawParameterValue("vcfFreq")->load() == 99.0f);
  b.guardaEstado("{quebrado"); OK(anda(b, 0.1) < 1e-3f);
  std::printf(falhas ? "%d falha(s)\n" : "estado: tudo certo\n", falhas); return falhas ? 1 : 0;
}
