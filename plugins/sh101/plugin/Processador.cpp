#include "Processador.h"

static comum::Ficha ficha101() {
  constexpr auto S = comum::Tipo::livre, O = comum::Tipo::opcoes;
  return {"Monza 101", "Monza101", {
    {"lfoRate", "LFO Rate", S, 0, 1, .45f}, {"lfoWave", "LFO Waveform", O, 0, 3, 0, "Triangle|Square|Random|Noise"}, {"vcoMod", "VCO Mod", S, 0, 1, 0}, {"range", "VCO Range", O, 0, 3, 1, "16'|8'|4'|2'"},
    {"pw", "Pulse Width", S, 0, 1, .5f}, {"pwmSrc", "PWM Source", O, 0, 2, 1, "LFO|Manual|Env"}, {"pulse", "Pulse Level", S, 0, 1, 0}, {"saw", "Saw Level", S, 0, 1, .8f}, {"sub", "Sub Osc Level", S, 0, 1, .5f}, {"noise", "Noise Level", S, 0, 1, 0},
    {"subMode", "Sub Osc Mode", O, 0, 2, 0, "1 Oct|2 Oct|2 Oct 25%"}, {"vcfFreq", "VCF Freq", S, 0, 1, .45f}, {"vcfRes", "VCF Res", S, 0, 1, .35f}, {"vcfEnv", "VCF Env", S, 0, 1, .5f}, {"vcfMod", "VCF Mod", S, 0, 1, 0}, {"vcfKybd", "VCF Kybd", S, 0, 1, .5f},
    {"vcaMode", "VCA Mode", O, 0, 1, 0, "Env|Gate"}, {"A", "Attack", S, 0, 1, .05f}, {"D", "Decay", S, 0, 1, .45f}, {"S", "Sustain", S, 0, 1, .4f}, {"R", "Release", S, 0, 1, .3f}, {"trig", "Env Trigger", O, 0, 2, 0, "Gate+Trig|Gate|LFO"},
    {"volume", "Volume", S, 0, 1, .7f}, {"tune", "Tune", S, 0, 1, .5f}, {"porta", "Portamento", S, 0, 1, .25f}, {"portaSw", "Portamento Mode", O, 0, 2, 1, "On|Off|Auto"}, {"transpose", "Transpose", O, 0, 2, 1, "High|Middle|Low"},
    {"arp", "Arpeggio", O, 0, 3, 0, "Off|Up|U&D|Down"}, {"hold", "Hold", comum::Tipo::chave, 0, 1, 0}, {"bendVco", "Bender VCO", S, 0, 1, .3f}, {"bendVcf", "Bender VCF", S, 0, 1, .3f}, {"bend", "Bender", S, -1, 1, 0}}, 1360, 788, 10.0};
}
Processador::Processador() : Mono(ficha101(), sh::campo) {}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
