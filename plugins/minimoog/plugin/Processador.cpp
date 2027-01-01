#include "Processador.h"

static comum::Ficha fichaD() {
  constexpr auto S = comum::Tipo::livre, O = comum::Tipo::opcoes, C = comum::Tipo::chave;
  constexpr auto PE = "LO|32'|16'|8'|4'|2'", ON = "Triangle|Shark|Saw|Square|Wide Pulse|Narrow Pulse";
  return {"Monza D", "MonzaD", {
    {"tune", "Tune", S, 0, 1, .5f}, {"glide", "Glide", S, 0, 1, .3f}, {"modMix", "Modulation Mix", S, 0, 1, .5f}, {"modA", "Mod Source A", O, 0, 1, 0, "Osc 3|Filter EG"}, {"modB", "Mod Source B", O, 0, 1, 1, "Noise|LFO"},
    {"r1", "Osc 1 Range", O, 0, 5, 3, PE}, {"w1", "Osc 1 Waveform", O, 0, 5, 2, ON}, {"r2", "Osc 2 Range", O, 0, 5, 3, PE}, {"f2", "Osc 2 Frequency", S, 0, 1, .51f}, {"w2", "Osc 2 Waveform", O, 0, 5, 2, ON},
    {"r3", "Osc 3 Range", O, 0, 5, 2, PE}, {"f3", "Osc 3 Frequency", S, 0, 1, .5f}, {"w3", "Osc 3 Waveform", O, 0, 5, 3, ON}, {"oscMod", "Oscillator Modulation", C, 0, 1, 0}, {"osc3k", "Osc 3 Control", C, 0, 1, 1},
    {"v1", "Osc 1 Volume", S, 0, 1, .7f}, {"on1", "Osc 1 On", C, 0, 1, 1}, {"v2", "Osc 2 Volume", S, 0, 1, .7f}, {"on2", "Osc 2 On", C, 0, 1, 1}, {"v3", "Osc 3 Volume", S, 0, 1, .5f}, {"on3", "Osc 3 On", C, 0, 1, 1},
    {"vn", "Noise Volume", S, 0, 1, 0}, {"onN", "Noise On", C, 0, 1, 0}, {"noise", "Noise Type", O, 0, 1, 0, "White|Pink"}, {"filtMod", "Filter Modulation", C, 0, 1, 0}, {"kb1", "Keyboard Control 1", C, 0, 1, 1}, {"kb2", "Keyboard Control 2", C, 0, 1, 1},
    {"cutoff", "Cutoff Frequency", S, 0, 1, .55f}, {"emph", "Emphasis", S, 0, 1, .25f}, {"contour", "Amount of Contour", S, 0, 1, .5f}, {"fA", "Filter Attack", S, 0, 1, 0}, {"fD", "Filter Decay", S, 0, 1, .5f}, {"fS", "Filter Sustain", S, 0, 1, .3f},
    {"lA", "Loudness Attack", S, 0, 1, 0}, {"lD", "Loudness Decay", S, 0, 1, .6f}, {"lS", "Loudness Sustain", S, 0, 1, .7f}, {"volume", "Volume", S, 0, 1, .6f}, {"mainOut", "Main Output", C, 0, 1, 1}, {"a440", "A-440", C, 0, 1, 0}, {"power", "Power", C, 0, 1, 1},
    {"lfoRate", "LFO Rate", S, 0, 1, .35f}, {"glideOn", "Glide On", C, 0, 1, 0}, {"decayOn", "Decay On", C, 0, 1, 1}, {"hold", "Hold", C, 0, 1, 0}, {"modWheel", "Modulation Wheel", S, 0, 1, 0}, {"bend", "Pitch Wheel", S, -1, 1, 0}}, 1580, 1106, 10.0};
}
Processador::Processador() : Mono(fichaD(), mm::campo) {}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
