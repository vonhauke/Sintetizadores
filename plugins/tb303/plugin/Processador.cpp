#include "Processador.h"

static comum::Ficha ficha303() {
  constexpr auto S = comum::Tipo::livre;
  return {"Monza 303", "Monza303", {{"tuning", "Tuning", S, 0, 1, .5f}, {"cutoff", "Cut Off Freq", S, 0, 1, .38f}, {"reso", "Resonance", S, 0, 1, .7f}, {"envmod", "Env Mod", S, 0, 1, .55f}, {"decay", "Decay", S, 0, 1, .4f},
    {"accent", "Accent", S, 0, 1, .65f}, {"volume", "Volume", S, 0, 1, .7f}, {"wave", "Waveform", comum::Tipo::opcoes, 0, 1, 0, "Saw|Square"}}, 1200, 400, 1.0};
}
Processador::Processador() : Mono(ficha303(), tb::campo) {}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
