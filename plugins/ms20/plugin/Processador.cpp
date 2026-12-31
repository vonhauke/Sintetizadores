#include "Processador.h"

using comum::Tipo;

// Os padrões são o painel inicial da página. A ordem é a de parametro(), abaixo.
static comum::Ficha ficha20() {
  return {"Monza 20", "Monza20", {
    {"vco1Wave", "VCO 1 Wave Form", Tipo::opcoes, 0, 3, 1, "Triangle|Saw|Pulse|Noise"}, {"vco1Scale", "VCO 1 Scale", Tipo::opcoes, 0, 3, 2, "32'|16'|8'|4'"},
    {"vco2Wave", "VCO 2 Wave Form", Tipo::opcoes, 0, 3, 1, "Saw|Square|Pulse|Ring"}, {"vco2Scale", "VCO 2 Scale", Tipo::opcoes, 0, 3, 1, "16'|8'|4'|2'"},
    {"pw", "VCO 1 PW", Tipo::dezena, 0, 10, 0}, {"pitch", "VCO 2 Pitch", Tipo::dezena, -5, 5, 0},
    {"porta", "Portamento Time", Tipo::dezena, 0, 10, 0}, {"tune", "Master Tune", Tipo::dezena, -5, 5, 0},
    {"lvl1", "VCO 1 Level", Tipo::dezena, 0, 10, 7}, {"lvl2", "VCO 2 Level", Tipo::dezena, 0, 10, 6},
    {"fmMg", "FM MG/T.Ext", Tipo::dezena, 0, 10, 0}, {"fmEg1", "FM EG1/Ext", Tipo::dezena, 0, 10, 0},
    {"hpCut", "HPF Cutoff", Tipo::dezena, 0, 10, 0}, {"hpPeak", "HPF Peak", Tipo::dezena, 0, 10, 0},
    {"hpMg", "HPF MG/T.Ext", Tipo::dezena, 0, 10, 0}, {"hpEg2", "HPF EG2/Ext", Tipo::dezena, 0, 10, 0},
    {"lpCut", "LPF Cutoff", Tipo::dezena, 0, 10, 4.5f}, {"lpPeak", "LPF Peak", Tipo::dezena, 0, 10, 5},
    {"lpMg", "LPF MG/T.Ext", Tipo::dezena, 0, 10, 0}, {"lpEg2", "LPF EG2/Ext", Tipo::dezena, 0, 10, 4},
    {"mgWave", "MG Wave Form", Tipo::dezena, 0, 10, 5}, {"mgFreq", "MG Frequency", Tipo::dezena, 0, 10, 5},
    {"eg1Delay", "EG1 Delay Time", Tipo::dezena, 0, 10, 0}, {"eg1Attack", "EG1 Attack Time", Tipo::dezena, 0, 10, 0}, {"eg1Release", "EG1 Release Time", Tipo::dezena, 0, 10, 0},
    {"eg2Hold", "EG2 Hold Time", Tipo::dezena, 0, 10, 0}, {"eg2Attack", "EG2 Attack Time", Tipo::dezena, 0, 10, 0}, {"eg2Decay", "EG2 Decay Time", Tipo::dezena, 0, 10, 6},
    {"eg2Sustain", "EG2 Sustain Level", Tipo::dezena, 0, 10, 5}, {"eg2Release", "EG2 Release Time", Tipo::dezena, 0, 10, 5.5f},
    {"volume", "Volume", Tipo::dezena, 0, 10, 7},
    {"espLevel", "ESP Signal Level", Tipo::dezena, 0, 10, 5}, {"espLow", "ESP Low Cut Freq", Tipo::dezena, 0, 10, 0}, {"espHigh", "ESP High Cut Freq", Tipo::dezena, 0, 10, 10},
    {"espCv", "ESP CV Adjust", Tipo::dezena, 0, 10, 5}, {"espThr", "ESP Threshold Level", Tipo::dezena, 0, 10, 5},
    {"roda", "Control Wheel", Tipo::centesima, -1, 1, 0},
    {"hold", "Hold", Tipo::chave, 0, 1, 0},
  }, 1530, 868, 30.0};
}

Processador::Processador() : Base(ficha20()) { for (auto& c : cabos) c = -1; }
void Processador::prepareToPlay(double taxa, int) { motor.prepara(taxa); teclas.zera(); }

void Processador::parametro(int i, float v) {
  auto& p = motor.p;
  int* const inteiros[] = {&p.vco1Wave, &p.vco1Scale, &p.vco2Wave, &p.vco2Scale};
  double* const reais[] = {&p.pw, &p.pitch, &p.porta, &p.tune, &p.lvl1, &p.lvl2, &p.fmMg, &p.fmEg1, &p.hpCut, &p.hpPeak, &p.hpMg, &p.hpEg2, &p.lpCut, &p.lpPeak, &p.lpMg, &p.lpEg2,
    &p.mgWave, &p.mgFreq, &p.eg1Delay, &p.eg1Attack, &p.eg1Release, &p.eg2Hold, &p.eg2Attack, &p.eg2Decay, &p.eg2Sustain, &p.eg2Release, &p.volume,
    &p.espLevel, &p.espLow, &p.espHigh, &p.espCv, &p.espThr, &p.roda};
  constexpr int NR = 33; static_assert(sizeof(reais) / sizeof(reais[0]) == NR);
  if (i < 4) *inteiros[i] = juce::roundToInt(v);
  else if (i < 4 + NR) *reais[i - 4] = (double) v;
  else teclas.hold(v > 0.5f);
}

void Processador::mensagem(const juce::var& m) {
  if (m.getProperty("k", {}).toString() == "botao") envia({botao, (double) m.getProperty("v", 0.0) > 0.5 ? 1.0f : 0.0f});
}

void Processador::evento(const Evento& e) {
  switch (e.tipo) {
    case on: teclas.notaOn((int) e.v); break;
    case off: teclas.notaOff((int) e.v); break;
    case panico: teclas.soltaTudo(); break;
    case botao: motor.p.botao = (int) e.v; break;
    default: break;
  }
}

// Só notas, sem velocidade, em todos os canais. O pitch bend move a roda de controle, que só age com cabo no jack RODA.
void Processador::midi(const juce::MidiMessage& m) {
  if (m.isNoteOn()) teclas.notaOn(m.getNoteNumber());
  else if (m.isNoteOff()) teclas.notaOff(m.getNoteNumber());
  else if (m.isPitchWheel()) motor.p.roda = (m.getPitchWheelValue() - 8192) / 8192.0;
  else if (m.isController() && (m.getControllerNumber() == 120 || m.getControllerNumber() >= 123)) teclas.soltaTudo();
}

void Processador::rende(float* L, float* R, int n) {
  for (int d = 0; d < ms20::ND; d++) motor.cabo[(size_t) d] = cabos[(size_t) d].load();
  motor.processa(L, R, n);
  luzes = (motor.ledMg() ? 1 : 0) | (motor.ledPk() ? 2 : 0) | (motor.ledEt() ? 4 : 0);
}

void Processador::leEstado(const juce::var& v) {
  const auto c = v.getProperty("cabos", {});
  for (int d = 0; d < ms20::ND; d++) {
    const auto s = c.getProperty(ms20::DESTINOS[d], {}).toString(); int f = -1;
    for (int i = 0; i < ms20::NF; i++) if (s == ms20::FONTES[i]) f = i;
    cabos[(size_t) d] = f;
  }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
