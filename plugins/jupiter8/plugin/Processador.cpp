#include "Processador.h"

#include <deque>
#include <string>

using comum::Def; using comum::Tipo;

// Os 51 controles de uma seção, para Upper (ids com u) e Lower (ids com l), e depois os globais com o nome da página.
static comum::Ficha ficha8() {
  constexpr auto S = Tipo::livre, C = Tipo::chave, O = Tipo::opcoes;
  static const Def SECAO[] = {
    {"lfoRate", "LFO Rate", S, 0, 10, 5}, {"lfoDelay", "LFO Delay", S, 0, 10, 0}, {"lfoWave", "LFO Waveform", O, 0, 3, 0, "Sine|Saw|Square|Random"},
    {"fmLfo", "VCO LFO Mod", S, 0, 10, 0}, {"fmEnv", "VCO Env Mod", S, 0, 10, 0}, {"fmDest", "VCO Mod Destination", O, 0, 2, 1, "VCO-1|Both|VCO-2"},
    {"pwm", "Pulse Width Mod", S, 0, 10, 0}, {"pwmSrc", "PWM Source", O, 0, 2, 1, "LFO|Manual|Env-1"}, {"cross", "Cross Mod", S, 0, 10, 0},
    {"v1Range", "VCO-1 Range", O, 0, 3, 1, "16'|8'|4'|2'"}, {"v1Wave", "VCO-1 Waveform", O, 0, 3, 1, "Triangle|Saw|Pulse|Square"},
    {"sync", "VCO-2 Sync", C, 0, 1, 0}, {"v2Low", "VCO-2 Low Freq", C, 0, 1, 0}, {"v2Range", "VCO-2 Range", Tipo::inteiro, 0, 36, 12}, {"v2Fine", "VCO-2 Fine Tune", S, -1, 1, 0},
    {"v2Wave", "VCO-2 Waveform", O, 0, 3, 1, "Sine|Saw|Pulse|Noise"}, {"mix", "Source Mix", S, 0, 10, 5}, {"hpf", "HPF Cutoff", S, 0, 10, 0},
    {"cut", "VCF Cutoff", S, 0, 10, 7}, {"res", "VCF Resonance", S, 0, 10, 2}, {"slope", "VCF Slope", O, 0, 1, 1, "-12 dB|-24 dB"}, {"envMod", "VCF Env Mod", S, 0, 10, 0},
    {"envSrc", "VCF Env Source", O, 0, 1, 1, "Env-1|Env-2"}, {"vcfLfo", "VCF LFO Mod", S, 0, 10, 0}, {"key", "VCF Key Follow", S, 0, 10, 5},
    {"level", "VCA Level", S, 0, 10, 8}, {"vcaLfo", "VCA LFO Mod", Tipo::inteiro, 0, 3, 0},
    {"a1", "Env-1 Attack", S, 0, 10, 0}, {"d1", "Env-1 Decay", S, 0, 10, 5}, {"s1", "Env-1 Sustain", S, 0, 10, 0}, {"r1", "Env-1 Release", S, 0, 10, 3}, {"k1", "Env-1 Key Follow", C, 0, 1, 0}, {"pol1", "Env-1 Inverted", C, 0, 1, 0},
    {"a2", "Env-2 Attack", S, 0, 10, 0.3f}, {"d2", "Env-2 Decay", S, 0, 10, 5}, {"s2", "Env-2 Sustain", S, 0, 10, 8}, {"r2", "Env-2 Release", S, 0, 10, 3}, {"k2", "Env-2 Key Follow", C, 0, 1, 0},
    {"vco1Bend", "VCO-1 Bend", C, 0, 1, 1}, {"vco2Bend", "VCO-2 Bend", C, 0, 1, 1}, {"vcfBend", "VCF Bend", C, 0, 1, 0}, {"vcoMod", "VCO Mod", C, 0, 1, 1}, {"vcfMod", "VCF Mod", C, 0, 1, 0},
    {"bendVco", "Bend VCO Amount", S, 0, 10, 5}, {"bendVcf", "Bend VCF Amount", S, 0, 10, 0}, {"lfoVco", "LFO Mod VCO Amount", S, 0, 10, 0}, {"lfoVcf", "LFO Mod VCF Amount", S, 0, 10, 0}, {"rise", "LFO Mod Rise Time", S, 0, 10, 0},
    {"port", "Portamento", S, 0, 10, 0}, {"portMode", "Portamento Mode", O, 0, 2, 1, "Upper Only|Off|On"}, {"assign", "Assign Mode", O, 0, 3, 0, "Poly 1|Poly 2|Solo|Unison"}};
  static std::deque<std::string> textos;                   // a Ficha guarda só ponteiros, que valem para todas as cópias do plugin
  const auto txt = [](std::string s) { textos.push_back(std::move(s)); return textos.back().c_str(); };
  std::vector<Def> d;
  for (const char* s : {"u", "l"}) for (Def x : SECAO) { x.id = txt(std::string(s) + x.id); x.nome = txt(std::string(*s == 'u' ? "Upper " : "Lower ") + x.nome); d.push_back(x); }
  for (const Def& x : std::initializer_list<Def>{{"keyMode", "Key Mode", O, 0, 2, 0, "Whole|Split|Dual"}, {"split", "Split Point", Tipo::inteiro, 36, 96, 60}, {"volume", "Volume", S, 0, 10, 8}, {"balance", "Balance", S, 0, 10, 5},
    {"tune", "Master Tune", S, -1, 1, 0}, {"holdU", "Hold Upper", C, 0, 1, 0}, {"holdL", "Hold Lower", C, 0, 1, 0}, {"arpMode", "Arpeggio Mode", O, 0, 4, 0, "Off|Up|Down|U&D|Random"}, {"arpRange", "Arpeggio Range", Tipo::inteiro, 1, 4, 4},
    {"arpRate", "Arpeggio Rate", S, 0, 10, 5}, {"arpExt", "Arpeggio Clock", O, 0, 1, 0, "Internal|Live"}, {"bend", "Bender", S, -1, 1, 0}, {"lfoBtn", "LFO Modulation", C, 0, 1, 0}, {"power", "Power", C, 0, 1, 1}}) d.push_back(x);
  return {"Monza 8", "Monza8", d, 2580, 1130, 20.0};
}

Processador::Processador() : Base([]() -> const comum::Ficha& { static const comum::Ficha f = ficha8(); return f; }()) {}
void Processador::prepareToPlay(double taxa, int) { motor.prepara(taxa); teclas.zera(); }

void Processador::parametro(int i, float v) {
  const char* id = ficha.defs[(size_t) i].id;
  if (const auto g = jup::campoGlobal(id)) {
    if (g == &jup::Global::holdU) { holdU = v > 0.5f; aplicaHold(); } else if (g == &jup::Global::holdL) { holdL = v > 0.5f; aplicaHold(); }
    else if (g == &jup::Global::lfoBtn) { lfoBt = v > 0.5f; motor.poe(g, lfoBt || roda); }
    else { motor.poe(g, (double) v); if (g == &jup::Global::keyMode) aplicaHold(); }
  }
  else if (const auto c = jup::campoPatch(id + 1)) {
    const size_t s = id[0] == 'u' ? 0 : 1; double& x = motor.patch[s].*c;
    if (c == &jup::Patch::assign && x != (double) v && (s == 0 || motor.global().keyMode != 0)) motor.soltaTudo();   // cada modo guarda as teclas de um jeito: trocar com notas presas as deixaria soando
    x = (double) v;
  }
  else { ligado = v > 0.5f; if (!ligado) teclas.soltaTudo(); }
}
// O pedal age como os botões HOLD; em SPLIT, só no Lower (a)
void Processador::aplicaHold() {
  motor.poe(&jup::Global::holdU, holdU || (pedal && motor.global().keyMode != 1)); motor.poe(&jup::Global::holdL, holdL || pedal); motor.soltaArpPreso();
}
void Processador::mensagem(const juce::var& m) { if (m.getProperty("t", {}).toString() == "tune") envia({tune, 0}); }
void Processador::evento(const Evento& e) {
  if (e.tipo == panico) teclas.soltaTudo(); else if (e.tipo == tune) motor.afina(); else if (!ligado) return;
  else if (e.tipo == on) teclas.notaOn((int) e.v); else if (e.tipo == off) teclas.notaOff((int) e.v);
}
void Processador::midi(const juce::MidiMessage& m) {       // (a) o teclado do aparelho não tem velocidade
  if (m.isNoteOn()) { if (ligado) teclas.notaOn(m.getNoteNumber()); }
  else if (m.isNoteOff()) teclas.notaOff(m.getNoteNumber());
  else if (m.isPitchWheel()) motor.poe(&jup::Global::bend, (m.getPitchWheelValue() - 8192) / 8192.0);
  else if (m.isController()) {
    const int c = m.getControllerNumber(), v = m.getControllerValue();
    if (c == 1) { roda = v >= 64; motor.poe(&jup::Global::lfoBtn, lfoBt || roda); } else if (c == 64) { pedal = v >= 64; aplicaHold(); } else if (c == 120 || c >= 123) teclas.soltaTudo();
  }
}
void Processador::rende(float* L, float* R, int n) {       // ARPEGGIO em EXT: um passo a cada semicolcheia do Live
  motor.relogio(tempo.ppq * 4, tempo.tocando ? tempo.bpm / 15 / getSampleRate() : 0);
  motor.processa(L, R, n);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
