#include "Processador.h"

#include <deque>
#include <string>

using comum::Def; using comum::Tipo;

// Primeiro os números da voz, na ordem da struct Patch e de idsDaVoz() em plano.mjs; depois os globais.
static comum::Ficha ficha7() {
  static std::deque<std::string> textos;                   // a Ficha guarda só ponteiros, que valem para todas as cópias do plugin
  const auto txt = [](std::string s) { textos.push_back(std::move(s)); return textos.back().c_str(); };
  const auto lista = [&](int n, auto f) { std::string s; for (int i = 0; i < n; i++) s += (i ? "|" : "") + f(i); return txt(s); };
  const auto nota = [](int n) { static const char* const N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; return N[n % 12] + std::to_string(n / 12 - 2); };
  const char* const detune = lista(15, [](int i) { return (i > 7 ? "+" : "") + std::to_string(i - 7); });
  const char* const ponto = lista(100, [&](int i) { return nota(21 + i); });
  const char* const curva = "-LIN|-EXP|+EXP|+LIN";
  const dx::Patch P = dx::inicial(); const int* padrao = reinterpret_cast<const int*>(&P); std::vector<Def> d;
  const auto voz = [&](const std::string& id, const std::string& nome, Tipo t, int max, const char* op = "") { d.push_back({txt(id), txt(nome), t, 0, (float) max, (float) padrao[d.size()], op}); };
  const auto quatro = [&](const std::string& id, const std::string& nome) { for (const char* x : {"1", "2", "3", "4"}) voz(id + x, nome + " " + x, Tipo::inteiro, 99); };
  for (int o = 1; o <= 6; o++) {
    const std::string i = "op" + std::to_string(o), n = "OP" + std::to_string(o) + " ";
    quatro(i + "r", n + "EG Rate"); quatro(i + "l", n + "EG Level");
    voz(i + "bp", n + "Break Point", Tipo::opcoes, 99, ponto); voz(i + "ld", n + "Left Depth", Tipo::inteiro, 99); voz(i + "rd", n + "Right Depth", Tipo::inteiro, 99);
    voz(i + "lc", n + "Left Curve", Tipo::opcoes, 3, curva); voz(i + "rc", n + "Right Curve", Tipo::opcoes, 3, curva); voz(i + "rs", n + "Rate Scaling", Tipo::inteiro, 7);
    voz(i + "ams", n + "Amp Mod Sens", Tipo::inteiro, 3); voz(i + "kvs", n + "Key Velocity", Tipo::inteiro, 7); voz(i + "ol", n + "Output Level", Tipo::inteiro, 99);
    voz(i + "modo", n + "Mode", Tipo::opcoes, 1, "Ratio|Fixed"); voz(i + "coarse", n + "Freq Coarse", Tipo::inteiro, 31); voz(i + "fine", n + "Freq Fine", Tipo::inteiro, 99); voz(i + "det", n + "Detune", Tipo::opcoes, 14, detune);
  }
  quatro("pr", "Pitch EG Rate"); quatro("pl", "Pitch EG Level");
  voz("alg", "Algorithm", Tipo::opcoes, 31, lista(32, [](int i) { return std::to_string(i + 1); })); voz("fb", "Feedback", Tipo::inteiro, 7); voz("sync", "Osc Key Sync", Tipo::chave, 1);
  voz("lfoV", "LFO Speed", Tipo::inteiro, 99); voz("lfoD", "LFO Delay", Tipo::inteiro, 99); voz("lfoPmd", "LFO PM Depth", Tipo::inteiro, 99); voz("lfoAmd", "LFO AM Depth", Tipo::inteiro, 99); voz("lfoSync", "LFO Key Sync", Tipo::chave, 1);
  voz("lfoW", "LFO Wave", Tipo::opcoes, 5, "Triangle|Saw Down|Saw Up|Square|Sine|S/Hold"); voz("pms", "Pitch Mod Sens", Tipo::inteiro, 7); voz("tr", "Transpose", Tipo::opcoes, 48, lista(49, [](int i) { return (i > 24 ? "+" : "") + std::to_string(i - 24); }));

  for (const Def& x : std::initializer_list<Def>{{"tune", "Master Tune", Tipo::inteiro, -75, 75, 0}, {"mono", "Poly/Mono", Tipo::opcoes, 0, 1, 0, "Poly|Mono"}, {"bendRange", "Pitch Bend Range", Tipo::inteiro, 0, 12, 2}, {"bendStep", "Pitch Bend Step", Tipo::inteiro, 0, 12, 0},
    {"portaModo", "Portamento Mode", Tipo::opcoes, 0, 1, 0, "Retain/Fingered|Follow/Full Time"}, {"gliss", "Glissando", Tipo::chave, 0, 1, 0}, {"portaTime", "Portamento Time", Tipo::inteiro, 0, 99, 0}, {"vol", "Volume", Tipo::centesima, 0, 1, 1}}) d.push_back(x);
  const char* const ids[] = {"wheel", "foot", "breath", "at"}; const char* const nomes[] = {"Mod Wheel", "Foot", "Breath", "Aftertouch"}; const dx::Global G;
  for (size_t c = 0; c < dx::NC; c++) {
    const std::string i = ids[c], n = nomes[c]; const auto& g = G.ctl[c];
    d.push_back({txt(i + "Range"), txt(n + " Range"), Tipo::inteiro, 0, 99, (float) g.range}); d.push_back({txt(i + "Pitch"), txt(n + " to Pitch"), Tipo::chave, 0, 1, (float) g.pitch});
    d.push_back({txt(i + "Amp"), txt(n + " to Amplitude"), Tipo::chave, 0, 1, (float) g.amp}); d.push_back({txt(i + "Bias"), txt(n + " to EG Bias"), Tipo::chave, 0, 1, (float) g.bias});
  }
  for (size_t c = 0; c < dx::NC; c++) d.push_back({ids[c], nomes[c], Tipo::centesima, 0, 1, 0});
  d.push_back({"bend", "Pitch Bend", Tipo::centesima, -1, 1, 0}); d.push_back({"hold", "Hold", Tipo::chave, 0, 1, 0});
  for (int o = 1; o <= 6; o++) d.push_back({txt("opOn" + std::to_string(o)), txt("OP" + std::to_string(o) + " On"), Tipo::chave, 0, 1, 1});
  return {"Monza 7", "Monza7", d, 2165, 950, 20.0};
}

Processador::Processador() : Base([]() -> const comum::Ficha& { static const comum::Ficha f = ficha7(); return f; }()) {}
void Processador::prepareToPlay(double taxa, int) { motor.prepara(taxa); teclas.zera(); }

void Processador::parametro(int i, float v) {
  auto& g = motor.g; const int n = juce::roundToInt(v);
  if (i < dx::NP) {
    if (i < 126 && i % 21 == 16) { ol[(size_t) (i / 21)] = n; poeOl(i / 21); } else reinterpret_cast<int*>(&motor.p)[i] = n;
    return;
  }
  i -= dx::NP;
  if (i < 8) switch (i) {
    case 0: g.tune = n; return; case 1: if (g.mono != n) { g.mono = n; teclas.soltaTudo(); } return; case 2: g.bendRange = n; return; case 3: g.bendStep = n; return;
    case 4: g.portaModo = n; return; case 5: g.gliss = n; return; case 6: g.portaTime = n; return; default: g.vol = (double) v; return;
  }
  i -= 8;
  if (i < 16) { auto& c = g.ctl[(size_t) (i / 4)]; (i % 4 == 0 ? c.range : i % 4 == 1 ? c.pitch : i % 4 == 2 ? c.amp : c.bias) = n; return; }
  i -= 16;
  if (i < 4) g.cv[(size_t) i] = (double) v; else if (i == 4) g.bend = (double) v; else if (i == 5) { hold = n != 0; sustenta(); } else { opOn[(size_t) (i - 6)] = n != 0; poeOl(i - 6); }
}
void Processador::evento(const Evento& e) {
  if (e.tipo == panico) teclas.soltaTudo(); else if (e.tipo == on) teclas.notaOn((int) e.v, e.vel); else if (e.tipo == off) teclas.notaOff((int) e.v);
}
void Processador::midi(const juce::MidiMessage& m) {
  auto& g = motor.g;
  if (m.isNoteOn()) teclas.notaOn(m.getNoteNumber(), m.getVelocity());
  else if (m.isNoteOff()) teclas.notaOff(m.getNoteNumber());
  else if (m.isPitchWheel()) g.bend = (m.getPitchWheelValue() - 8192) / 8192.0;
  else if (m.isChannelPressure()) g.cv[dx::toque] = m.getChannelPressureValue() / 127.0;
  else if (m.isController()) {
    const int c = m.getControllerNumber(); const double v = m.getControllerValue() / 127.0;
    if (c == 64) { pedal = v >= 0.5; sustenta(); } else if (c == 1) g.cv[dx::wheel] = v; else if (c == 2) g.cv[dx::breath] = v; else if (c == 4) g.cv[dx::foot] = v;
    else if (c == 5) g.portaTime = juce::roundToInt(v * 99); else if (c == 7) g.vol = v; else if (c == 120 || c >= 123) teclas.soltaTudo();
  }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
