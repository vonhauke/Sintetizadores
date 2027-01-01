#include "Processador.h"

#include <deque>
#include <string>

using comum::Def; using comum::Tipo;
namespace { enum { toca = comum::Base::primeiroLivre }; }

// maquina, swing e run; depois um parâmetro por controle de cada peça: v808_bd_start...
static comum::Ficha fichaDrums() {
  static std::deque<std::string> textos;                   // a Ficha guarda só ponteiros, que valem para todas as cópias do plugin
  const auto txt = [](std::string s) { textos.push_back(std::move(s)); return textos.back().c_str(); };
  std::vector<Def> d{{"maquina", "Machine", Tipo::opcoes, 0, 3, 0, "808|909|606|707"}, {"swing", "Swing", Tipo::inteiro, 0, 50, 0}, {"run", "Sequencer Run", Tipo::chave, 0, 1, 1}};
  for (auto& m : bt::MAQUINAS) for (int i = 0; i < m.n; i++) for (int k = 0; k < m.s[(size_t) i].n; k++) {
    const auto& s = m.s[(size_t) i]; const auto& p = s.p[(size_t) k]; const std::string maq = m.nome;
    d.push_back({txt("v" + maq + "_" + s.id + "_" + p.id), txt(maq + " " + s.nome + ": " + p.nome), Tipo::inteiro, (float) p.min, (float) p.max, (float) p.val});
  }
  return {"Monza Drums", "MonzaDrums", d, 1320, 900, 3.0};
}

Processador::Processador() : Base([]() -> const comum::Ficha& { static const comum::Ficha f = fichaDrums(); return f; }()) {
  for (size_t m = 0; m < bt::NM; m++) for (int i = 0; i < bt::MAQUINAS[m].n; i++) for (int k = 0; k < bt::MAQUINAS[m].s[(size_t) i].n; k++) onde.push_back({(uint8_t) m, (uint8_t) i, (uint8_t) bt::MAQUINAS[m].s[(size_t) i].p[(size_t) k].c});
  leEstado({});
}
void Processador::parametro(int i, float v) {
  if (i >= 3) { const auto& o = onde[(size_t) i - 3]; motor.val[o.m][o.s][o.c] = (double) v; return; }
  if (i == 0) motor.trocaMaquina(juce::roundToInt(v)); else if (i == 1) motor.swing = (double) v / 100; else run = v > 0.5f;
}
void Processador::evento(const Evento& e) { if (e.tipo == toca) motor.toca((int) e.v); else if (e.tipo == panico) motor.panico(); }
void Processador::midi(const juce::MidiMessage& m) {       // mapa General MIDI: 36 bumbo, 38 caixa, 42 hat...
  if (m.isNoteOn()) motor.notaOn(m.getNoteNumber(), m.getVelocity());
  else if (m.isController() && (m.getControllerNumber() == 120 || m.getControllerNumber() >= 123)) motor.panico();
}
void Processador::rende(float* L, float* R, int n) {
  motor.relogio(run && tempo.tocando, tempo.ppq * 4, tempo.bpm * 4 / (60 * getSampleRate())); motor.processa(L, R, n);
  passo = motor.passo(); tocando = run && tempo.tocando; bpm = (float) tempo.bpm;
}
bool Processador::noTique(juce::DynamicObject& o) {
  bool algo = false; const auto muda = [&](auto& visto, auto agora, const char* k) { if (juce::exactlyEqual((double) visto, (double) agora)) return; visto = agora; o.setProperty(k, agora); algo = true; };
  if ((int) tocando.load() != tocandoVisto) passoVisto = -1;
  muda(tocandoVisto, (int) tocando.load(), "toca"); muda(bpmVisto, bpm.load(), "bpm"); if (tocando) muda(passoVisto, passo.load(), "passo");
  return algo;
}
void Processador::mensagem(const juce::var& m) {
  const auto t = m.getProperty("t", {}).toString();
  if (t == "toca") envia({toca, (float) (int) m.getProperty("i", -1)}); else if (t == "pronto2") { tocandoVisto = passoVisto = -1; bpmVisto = 0; }   // janela nova: mandar tudo de novo
}
// {"m808": {"bd": [passos (um bit cada), mute, solo]}}; o que faltar fica como na página nova
void Processador::leEstado(const juce::var& v) {
  for (size_t m = 0; m < bt::NM; m++) {
    const auto maq = v.getProperty(juce::Identifier("m" + juce::String(bt::MAQUINAS[m].nome)), {}); int mudos = 0, solos = 0;
    for (int i = 0; i < bt::MAQUINAS[m].n; i++) {
      const auto& s = bt::MAQUINAS[m].s[(size_t) i]; const auto l = maq.getProperty(juce::Identifier(s.id), {}); int b = s.batida;
      if (l.isArray() && l.size() == 3) { const auto liga = [&](int k) { return l[k].isInt() || l[k].isInt64() || l[k].isDouble() || l[k].isBool() ? (int) l[k] : 0; }; b = liga(0) & 0xffff; if (liga(1)) mudos |= 1 << i; if (liga(2)) solos |= 1 << i; }
      motor.passos[m][(size_t) i] = (uint16_t) b;
    }
    motor.ouve[m] = (uint16_t) (solos ? solos : ~mudos & 0x7fff);
  }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
