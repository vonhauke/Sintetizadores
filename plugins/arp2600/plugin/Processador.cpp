#include "Processador.h"

using comum::Tipo;

// Os padrões são o painel inicial da página. Os ids iguais aos campos do motor vão direto para ele; os do fim são tratados aqui.
static comum::Ficha ficha2600() {
  constexpr auto G = Tipo::livre;
  return {"Monza 2600", "Monza2600", {
    {"preGain", "Preamp Gain", G, 0, 1, 0}, {"preRange", "Preamp Range", Tipo::opcoes, 0, 2, 0, "x10|x100|x1000"}, {"ef", "Env Follower Input", G, 0, 1, 0},
    {"rmA", "Ring Mod Left", G, 0, 1, 0}, {"rmB", "Ring Mod Right", G, 0, 1, 0}, {"rmDC", "Ring Mod Coupling", Tipo::opcoes, 0, 1, 0, "Audio|DC"},
    {"f1", "VCO 1 Frequency", G, 0, 1, 0.27187f}, {"fine1", "VCO 1 Fine Tune", G, -1, 1, 0}, {"lf1", "VCO 1 Range", Tipo::opcoes, 0, 1, 0, "Audio|LF"},
    {"v1b", "VCO 1 FM 2", G, 0, 1, 0}, {"v1c", "VCO 1 FM 3", G, 0, 1, 0}, {"v1d", "VCO 1 FM 4", G, 0, 1, 0},
    {"f2", "VCO 2 Frequency", G, 0, 1, 0.27187f}, {"fine2", "VCO 2 Fine Tune", G, -1, 1, 0.01f}, {"lf2", "VCO 2 Range", Tipo::opcoes, 0, 1, 0, "Audio|LF"}, {"pw2", "VCO 2 Pulse Width", G, 10, 90, 50},
    {"v2b", "VCO 2 FM 2", G, 0, 1, 0}, {"v2c", "VCO 2 FM 3", G, 0, 1, 0}, {"v2d", "VCO 2 FM 4", G, 0, 1, 0}, {"pwm2", "VCO 2 PWM", G, 0, 1, 0},
    {"f3", "VCO 3 Frequency", G, 0, 1, 0.17153f}, {"fine3", "VCO 3 Fine Tune", G, -1, 1, 0}, {"lf3", "VCO 3 Range", Tipo::opcoes, 0, 1, 0, "Audio|LF"}, {"pw3", "VCO 3 Pulse Width", G, 10, 90, 50},
    {"v3b", "VCO 3 FM 2", G, 0, 1, 0}, {"v3c", "VCO 3 FM 3", G, 0, 1, 0}, {"v3d", "VCO 3 FM 4", G, 0, 1, 0},
    {"ff", "VCF Frequency", G, 0, 1, 0.45f}, {"ffine", "VCF Fine Tune", G, -1, 1, 0}, {"res", "VCF Resonance", G, 0, 1, 0.2f},
    {"fa1", "VCF Ring Mod", G, 0, 1, 0}, {"fa2", "VCF VCO 1", G, 0, 1, 0.7f}, {"fa3", "VCF VCO 2", G, 0, 1, 0.7f}, {"fa4", "VCF VCO 3", G, 0, 1, 0}, {"fa5", "VCF Noise", G, 0, 1, 0},
    {"fc2", "VCF Control 2", G, 0, 1, 0.45f}, {"fc3", "VCF Control 3", G, 0, 1, 0},
    {"atk", "ADSR Attack", G, 0, 1, 0.05f}, {"dec", "ADSR Decay", G, 0, 1, 0.6f}, {"sus", "ADSR Sustain", G, 0, 1, 0.5f}, {"rel", "ADSR Release", G, 0, 1, 0.55f},
    {"arA", "AR Attack", G, 0, 1, 0.05f}, {"arR", "AR Release", G, 0, 1, 0.5f}, {"gateSw", "Envelope Gate", Tipo::opcoes, 0, 1, 0, "Keyboard|S/H"},
    {"gain0", "VCA Initial Gain", G, 0, 1, 0}, {"va1", "VCA Audio 1", G, 0, 1, 1}, {"va2", "VCA Audio 2", G, 0, 1, 0}, {"vlin", "VCA Linear", G, 0, 1, 1}, {"vexp", "VCA Exponential", G, 0, 1, 0},
    {"m1", "Mixer 1", G, 0, 1, 0}, {"m2", "Mixer 2", G, 0, 1, 0.75f}, {"pan", "Pan", G, -1, 1, 0}, {"revL", "Reverb Left", G, 0, 1, 0.25f}, {"revR", "Reverb Right", G, 0, 1, 0.25f},
    {"nCor", "Noise Color", G, 0, 1, 1}, {"nNiv", "Noise Level", G, 0, 1, 0.5f}, {"vp2", "Voltage Proc 2", G, 0, 1, 0}, {"vp4", "Voltage Proc 4", G, 0, 1, 0}, {"vp6", "Voltage Proc 6", G, 0, 1, 0},
    {"lag", "Lag Time", G, 0, 1, 0}, {"shLvl", "S/H Level", G, 0, 1, 0.5f}, {"shRate", "S/H Clock Rate", G, 0, 1, 0.5f},
    {"tune", "Keyboard Tune", G, -1, 1, 0}, {"porta", "Portamento", G, 0, 1, 0}, {"interval", "Tone Interval", G, 0, 2, 1},
    {"tuneOn", "Keyboard Tune Switch", Tipo::chave, 0, 1, 1}, {"portaOn", "Portamento Switch", Tipo::chave, 0, 1, 1}, {"intervalOn", "Tone Interval Switch", Tipo::chave, 0, 1, 1},
    {"power", "Power", Tipo::chave, 0, 1, 1}, {"hold", "Hold", Tipo::chave, 0, 1, 0},
  }, 2024, 1298, 30.0};
}

Processador::Processador() : Base(ficha2600()) {
  for (auto& c : cabos) c = -1;
  for (auto& d : ficha.defs) campos.push_back(arp::campo(d.id));
}
void Processador::prepareToPlay(double taxa, int) { motor.prepara(taxa); teclas.zera(); kGanho = 1 - std::exp(-1 / (0.015 * taxa)); }

void Processador::parametro(int i, float v) {
  const juce::StringRef id(ficha.defs[(size_t) i].id);
  if (id == juce::StringRef("tune")) tune = v; else if (id == juce::StringRef("porta")) porta = v; else if (id == juce::StringRef("interval")) interval = v;
  else if (const auto c = campos[(size_t) i]) motor.p.*c = (double) v;
  else if (id == juce::StringRef("tuneOn")) tuneOn = v > 0.5f; else if (id == juce::StringRef("portaOn")) portaOn = v > 0.5f; else if (id == juce::StringRef("intervalOn")) intervalOn = v > 0.5f;
  else if (id == juce::StringRef("power")) ligado = v > 0.5f;
  else if (id == juce::StringRef("hold")) teclas.hold(v > 0.5f);
}
void Processador::depoisDosParametros() {
  motor.p.tune = tuneOn ? tune : 0; motor.p.porta = portaOn ? porta : 0; motor.p.interval = intervalOn ? interval : 1;
  motor.atualiza();
}

void Processador::mensagem(const juce::var& m) {
  if (m.getProperty("t", {}).toString() == "manual") envia({manual, (double) m.getProperty("v", 0.0) > 0.5 ? 1.0f : 0.0f});
}
void Processador::evento(const Evento& e) {
  switch (e.tipo) {
    case on: teclas.notaOn((int) e.v); break;
    case off: teclas.notaOff((int) e.v); break;
    case panico: teclas.soltaTudo(); break;
    case manual: motor.manual(e.v > 0.5f); break;
    default: break;
  }
}
// Só notas, em todos os canais: o teclado do aparelho não tem velocidade, bend nem modulação.
void Processador::midi(const juce::MidiMessage& m) {
  if (m.isNoteOn()) teclas.notaOn(m.getNoteNumber());
  else if (m.isNoteOff()) teclas.notaOff(m.getNoteNumber());
  else if (m.isController() && (m.getControllerNumber() == 120 || m.getControllerNumber() >= 123)) teclas.soltaTudo();
}

void Processador::rende(float* L, float* R, int n) {
  bool mudou = false;
  for (size_t d = 0; d < cabos.size(); d++) if (const int c = cabos[d].load(); c != motor.cabo[d]) { motor.cabo[d] = c; mudou = true; }
  if (mudou) motor.religa();
  motor.processa(L, R, n);
  const double alvo = ligado ? 1 : 0;
  if (std::abs(ganho - alvo) > 0) for (int i = 0; i < n; i++) { ganho += (alvo - ganho) * kGanho; if (std::abs(alvo - ganho) < 1e-5) ganho = alvo; L[i] *= (float) ganho; R[i] *= (float) ganho; }
  else if (!ligado) { juce::FloatVectorOperations::clear(L, n); juce::FloatVectorOperations::clear(R, n); }
}

void Processador::leEstado(const juce::var& v) {
  std::array<int, arp::E::N> novo; novo.fill(-1);
  if (const auto* l = v.getProperty("cabos", {}).getArray()) for (auto& c : *l) {
    if (!c.isArray() || c.size() != 2 || c[0] == c[1]) continue;
    const int s = arp::saida(c[0].toString().toRawUTF8()), e = arp::entrada(c[1].toString().toRawUTF8());
    if (s >= 0 && e >= 0) novo[(size_t) e] = s;
  }
  for (size_t d = 0; d < cabos.size(); d++) cabos[d] = novo[d];
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
