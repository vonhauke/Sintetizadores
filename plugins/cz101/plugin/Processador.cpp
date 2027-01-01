#include "Processador.h"

#include <deque>
#include <string>

using comum::Def; using comum::Tipo;

// Primeiro os números do timbre, na ordem da struct Tom e de idsDoTom() em plano.mjs; depois os globais.
static comum::Ficha fichaCZ() {
  static std::deque<std::string> textos;                   // a Ficha guarda só ponteiros, que valem para todas as cópias do plugin
  const auto txt = [](std::string s) { textos.push_back(std::move(s)); return textos.back().c_str(); };
  std::vector<Def> d{
    {"lineSel", "Line Select", Tipo::opcoes, 0, 3, 2, "1|2|1+1'|1+2'"}, {"oct", "Octave", Tipo::inteiro, -1, 1, 0},
    {"detS", "Detune Sign", Tipo::opcoes, 0, 1, 1, "-|+"}, {"detO", "Detune Octave", Tipo::inteiro, 0, 3, 0}, {"detN", "Detune Note", Tipo::inteiro, 0, 11, 0}, {"detF", "Detune Fine", Tipo::inteiro, 0, 60, 12},
    {"vibW", "Vibrato Wave", Tipo::inteiro, 1, 4, 1}, {"vibD", "Vibrato Depth", Tipo::inteiro, 0, 99, 30}, {"vibR", "Vibrato Rate", Tipo::inteiro, 0, 99, 40}, {"vibP", "Vibrato Delay", Tipo::inteiro, 0, 99, 8},
    {"ring", "Ring Modulation", Tipo::chave, 0, 1, 0}, {"noise", "Noise Modulation", Tipo::chave, 0, 1, 0}};
  // timbre inicial da página: BRASS ENS.1, igual nas duas linhas
  const int R[3][3] = {{50, 50, 50}, {78, 60, 55}, {72, 50, 55}}, L[3][3] = {{0, 0, 0}, {99, 62, 0}, {99, 85, 0}};
  for (int l = 1; l <= 2; l++) {
    const std::string i = "l" + std::to_string(l), n = " " + std::to_string(l) + " ";
    d.push_back({txt(i + "w0"), txt("DCO" + n + "Wave First"), Tipo::inteiro, 1, 8, 1}); d.push_back({txt(i + "w1"), txt("DCO" + n + "Wave Second"), Tipo::inteiro, 0, 8, 0});
    d.push_back({txt(i + "kfW"), txt("DCW" + n + "Key Follow"), Tipo::inteiro, 0, 9, 3}); d.push_back({txt(i + "kfA"), txt("DCA" + n + "Key Follow"), Tipo::inteiro, 0, 9, 0});
    const char* const ids[] = {"dco", "dcw", "dca"}; const char* const nomes[] = {"DCO", "DCW", "DCA"};
    for (int e = 0; e < 3; e++) {
      const std::string ie = i + ids[e], ne = nomes[e] + n;
      for (int s = 1; s <= 8; s++) d.push_back({txt(ie + "R" + std::to_string(s)), txt(ne + "Rate " + std::to_string(s)), Tipo::inteiro, 0, 99, (float) (s <= 3 ? R[e][s - 1] : 50)});
      for (int s = 1; s <= 8; s++) d.push_back({txt(ie + "L" + std::to_string(s)), txt(ne + "Level " + std::to_string(s)), Tipo::inteiro, 0, 99, (float) (s <= 3 ? L[e][s - 1] : 0)});
      d.push_back({txt(ie + "Sus"), txt(ne + "Sustain Step"), Tipo::opcoes, 0, 8, e ? 2.0f : 0.0f, "Off|1|2|3|4|5|6|7|8"}); d.push_back({txt(ie + "End"), txt(ne + "End Step"), Tipo::inteiro, 1, 8, e ? 3.0f : 1.0f});
    }
  }
  for (const Def& x : std::initializer_list<Def>{{"solo", "Solo", Tipo::chave, 0, 1, 0}, {"mix", "Tone Mix", Tipo::chave, 0, 1, 0}, {"mixLevel", "Tone Mix Level", Tipo::inteiro, 1, 9, 9},
    {"portOn", "Portamento", Tipo::chave, 0, 1, 0}, {"portTime", "Portamento Time", Tipo::inteiro, 0, 99, 30}, {"vibOn", "Vibrato", Tipo::chave, 0, 1, 1}, {"bendRange", "Bend Range", Tipo::inteiro, 0, 12, 2},
    {"master", "Master Tune", Tipo::inteiro, -100, 100, 0}, {"transp", "Key Transpose", Tipo::inteiro, -5, 6, 0}, {"vol", "Volume", Tipo::centesima, 0, 1, 0.9f}, {"bend", "Pitch Bend", Tipo::centesima, -1, 1, 0},
    {"power", "Power", Tipo::chave, 0, 1, 1}, {"hold", "Hold", Tipo::chave, 0, 1, 0}}) d.push_back(x);
  return {"Monza CZ", "MonzaCZ", d, 1890, 760, 20.0};
}

Processador::Processador() : Base([]() -> const comum::Ficha& { static const comum::Ficha f = fichaCZ(); return f; }()) { for (int i = 0; i < cz::NT; i++) tom2[(size_t) i] = juce::roundToInt(ficha.defs[(size_t) i].padrao); }
void Processador::prepareToPlay(double taxa, int) { motor.prepara(taxa); teclas.zera(); }

void Processador::parametro(int i, float v) {
  auto& p = motor.p; const int n = juce::roundToInt(v);
  if (i < cz::NT) { reinterpret_cast<int*>(&motor.tom)[i] = n; return; }
  switch (i - cz::NT) {
    case 0: case 1: if ((i == cz::NT ? p.solo : p.mix) != n) { (i == cz::NT ? p.solo : p.mix) = n; if (n) (i == cz::NT ? p.mix : p.solo) = 0; teclas.soltaTudo(); } break;   // (a) excludentes
    case 2: p.mixLevel = n; break; case 3: p.portOn = n; break; case 4: p.portTime = n; break; case 5: p.vibOn = n; break; case 6: p.bendRange = n; break;
    case 7: p.master = n; break; case 8: p.transp = n; break; case 9: p.vol = (double) v; break; case 10: p.bend = (double) v; break;
    case 11: ligado = n; if (!ligado) teclas.soltaTudo(); break;
    default: teclas.hold(n); break;
  }
}
void Processador::evento(const Evento& e) {
  if (e.tipo == panico) teclas.soltaTudo(); else if (!ligado) return;
  else if (e.tipo == on) teclas.notaOn((int) e.v); else if (e.tipo == off) teclas.notaOff((int) e.v);
}
// O aparelho não tem velocidade. Os controles contínuos são os da especificação MIDI dele (a).
void Processador::midi(const juce::MidiMessage& m) {
  auto& p = motor.p;
  if (m.isNoteOn()) { if (ligado) teclas.notaOn(m.getNoteNumber()); }
  else if (m.isNoteOff()) teclas.notaOff(m.getNoteNumber());
  else if (m.isPitchWheel()) p.bend = (m.getPitchWheelValue() - 8192) / 8192.0;
  else if (m.isController()) {
    const int c = m.getControllerNumber(), v = m.getControllerValue();
    if (c == 64) motor.pedal(v >= 64); else if (c == 1) p.vibOn = v >= 64; else if (c == 65) p.portOn = v >= 64; else if (c == 5) p.portTime = juce::roundToInt(v / 127.0 * 99);
    else if (c == 120 || c >= 123) teclas.soltaTudo();
  }
}
void Processador::rende(float* L, float* R, int n) {
  int* t = reinterpret_cast<int*>(&motor.tom2); for (size_t i = 0; i < (size_t) cz::NT; i++) t[i] = tom2[i].load();
  motor.processa(L, R, n);
}
void Processador::leEstado(const juce::var& v) {
  const auto* l = v.getProperty("tom2", {}).getArray(); const bool vale = l != nullptr && l->size() == cz::NT;
  for (int i = 0; i < cz::NT; i++) { const auto& d = ficha.defs[(size_t) i]; tom2[(size_t) i] = juce::jlimit((int) d.min, (int) d.max, vale ? (int) (*l)[i] : juce::roundToInt(d.padrao)); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
