#include "Processador.h"

#include <cmath>
#include <limits>

#include "Editor.h"

namespace {
enum class Tipo { inteiro, dezena, opcoes, chave };
struct Def { const char* id; const char* nome; Tipo tipo; int min, max; float padrao; const char* opcoes; };
// Os ids são os nomes que a página usa. Os padrões são a memória de fábrica A11, como na página.
// Mudar um id ou a ordem das opções quebra projetos salvos.
const Def DEFS[] = {
  {"lfoRate", "LFO Rate", Tipo::inteiro, 0, 127, 20, ""}, {"lfoDelay", "LFO Delay Time", Tipo::inteiro, 0, 127, 49, ""},
  {"range", "DCO Range", Tipo::opcoes, 0, 2, 0, "16'|8'|4'"}, {"dcoLfo", "DCO LFO", Tipo::inteiro, 0, 127, 0, ""},
  {"pwm", "DCO PWM", Tipo::inteiro, 0, 127, 102, ""}, {"pwmMan", "DCO PWM Mode", Tipo::opcoes, 0, 1, 1, "LFO|MAN"},
  {"pulse", "DCO Pulse", Tipo::chave, 0, 1, 0, ""}, {"saw", "DCO Saw", Tipo::chave, 0, 1, 1, ""},
  {"sub", "DCO Sub", Tipo::inteiro, 0, 127, 0, ""}, {"noise", "DCO Noise", Tipo::inteiro, 0, 127, 0, ""},
  {"hpf", "HPF Freq", Tipo::inteiro, 0, 3, 1, ""},
  {"vcfFreq", "VCF Freq", Tipo::inteiro, 0, 127, 35, ""}, {"vcfRes", "VCF Res", Tipo::inteiro, 0, 127, 13, ""},
  {"envNeg", "VCF Env Polarity", Tipo::opcoes, 0, 1, 0, "+|-"}, {"vcfEnv", "VCF Env", Tipo::inteiro, 0, 127, 58, ""},
  {"vcfLfo", "VCF LFO", Tipo::inteiro, 0, 127, 0, ""}, {"vcfKybd", "VCF Kybd", Tipo::inteiro, 0, 127, 86, ""},
  {"vcaGate", "VCA Mode", Tipo::opcoes, 0, 1, 0, "ENV|GATE"}, {"vcaLevel", "VCA Level", Tipo::inteiro, 0, 127, 108, ""},
  {"envA", "Env Attack", Tipo::inteiro, 0, 127, 3, ""}, {"envD", "Env Decay", Tipo::inteiro, 0, 127, 49, ""},
  {"envS", "Env Sustain", Tipo::inteiro, 0, 127, 45, ""}, {"envR", "Env Release", Tipo::inteiro, 0, 127, 32, ""},
  {"chorus", "Chorus", Tipo::opcoes, 0, 2, 1, "Off|I|II"},
  {"volume", "Volume", Tipo::dezena, 0, 10, 8, ""}, {"porta", "Portamento", Tipo::dezena, 0, 10, 0, ""},
  {"portaOn", "Portamento On", Tipo::chave, 0, 1, 0, ""},
  {"bendDco", "Bender DCO", Tipo::dezena, 0, 10, 1.7f, ""}, {"bendVcf", "Bender VCF", Tipo::dezena, 0, 10, 0, ""}, {"bendLfo", "Bender LFO", Tipo::dezena, 0, 10, 5, ""},
  {"assign", "Assign Mode", Tipo::opcoes, 0, 2, 0, "Poly 1|Poly 2|Unison"},
  {"hold", "Hold", Tipo::chave, 0, 1, 0, ""}, {"seq", "Sequencer Play", Tipo::chave, 0, 1, 0, ""},
};
constexpr int NDEF = (int) (sizeof(DEFS) / sizeof(DEFS[0]));
}  // namespace

const juce::StringArray& Processador::ids() {
  static const juce::StringArray l = [] { juce::StringArray a; for (auto& d : DEFS) a.add(d.id); return a; }();
  return l;
}

juce::AudioProcessorValueTreeState::ParameterLayout Processador::leiaute() {
  static_assert(NDEF == NP, "NP precisa acompanhar DEFS");
  juce::AudioProcessorValueTreeState::ParameterLayout l;
  for (auto& d : DEFS) {
    const juce::ParameterID id{d.id, 1}; const juce::String nome(d.nome);
    switch (d.tipo) {
      case Tipo::inteiro: l.add(std::make_unique<juce::AudioParameterInt>(id, nome, d.min, d.max, (int) d.padrao)); break;
      case Tipo::dezena: l.add(std::make_unique<juce::AudioParameterFloat>(id, nome, juce::NormalisableRange<float>((float) d.min, (float) d.max, 0.1f), d.padrao,
          juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(v, 1); }))); break;
      case Tipo::opcoes: l.add(std::make_unique<juce::AudioParameterChoice>(id, nome, juce::StringArray::fromTokens(d.opcoes, "|", ""), (int) d.padrao)); break;
      case Tipo::chave: l.add(std::make_unique<juce::AudioParameterBool>(id, nome, d.padrao > 0.5f)); break;
    }
  }
  // só vale para o teclado da tela, como no aparelho; quem aplica é a página
  l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"transpose", 1}, "Key Transpose", -12, 12, 0));
  return l;
}

Processador::Processador()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Monza106", leiaute()) {
  for (int i = 0; i < NP; i++) crus[(size_t) i] = apvts.getRawParameterValue(DEFS[i].id);
  aplicados.fill(std::numeric_limits<float>::quiet_NaN());
  // a mesma sequência inicial da página
  const int n[] = {48, 48, 60, 55, 51, 51, 58, 55, 48, 48, 60, 63, 55, 55, 53, 50};
  for (int i = 0; i < 16; i++) passos[(size_t) i] = n[i] | ((i == 5 || i == 13 ? 'l' : i == 9 ? 'p' : 'n') << 8);
}

void Processador::prepareToPlay(double taxa, int) { exec.prepara(taxa); }

void Processador::aplicaParametros() {
  auto& p = motor.p; bool mudou = false;
  int* const alvosI[] = {&p.lfoRate, &p.lfoDelay, &p.range, &p.dcoLfo, &p.pwm, &p.pwmMan, &p.pulse, &p.saw, &p.sub, &p.noise, &p.hpf, &p.vcfFreq, &p.vcfRes, &p.envNeg, &p.vcfEnv,
    &p.vcfLfo, &p.vcfKybd, &p.vcaGate, &p.vcaLevel, &p.envA, &p.envD, &p.envS, &p.envR, &p.chorus};   // os 24 primeiros de DEFS
  constexpr int NI = (int) (sizeof(alvosI) / sizeof(alvosI[0]));
  static_assert(NI == 24);
  for (int i = 0; i < NP; i++) {
    const float v = crus[(size_t) i]->load();
    if (juce::exactlyEqual(v, aplicados[(size_t) i])) continue;
    aplicados[(size_t) i] = v; mudou = true;
    const int n = juce::roundToInt(v);
    if (i < NI) { *alvosI[i] = juce::jlimit(DEFS[i].min, DEFS[i].max, n); continue; }
    switch (i - NI) {
      case 0: p.volume = v / 10.0; break;
      case 1: p.porta = juce::jlimit(0, 127, (int) std::floor(v * 12.7 + 0.5)); break;
      case 2: p.portaOn = n; break;
      case 3: p.bendDco = v / 10.0; break;
      case 4: p.bendVcf = v / 10.0; break;
      case 5: p.bendLfo = v / 10.0; break;
      case 6: if (p.assign != n) { exec.soltaTudo(); p.assign = n; } break;
      case 7: exec.hold(n != 0); break;
      case 8: exec.ligaSeq(n != 0, carregado.exchange(false)); break;
      default: break;
    }
  }
  if (mudou) motor.atualiza();
  for (size_t i = 0; i < 16; i++) { const int x = passos[i].load(std::memory_order_relaxed); exec.seq[i] = {x & 127, (char) (x >> 8)}; }
}

void Processador::aplicaMidi(const juce::MidiMessage& m) {
  const int c = canal.load();
  if (m.getChannel() == 0 || (c != 0 && m.getChannel() != c)) return;
  if (m.isNoteOn()) exec.notaOn(m.getNoteNumber());        // (a) sem sensibilidade ao toque, como no aparelho
  else if (m.isNoteOff()) exec.notaOff(m.getNoteNumber());
  else if (m.isPitchWheel()) motor.p.bend = (m.getPitchWheelValue() - 8192) / 8192.0;
  else if (m.isController()) {
    const int n = m.getControllerNumber(), v = m.getControllerValue();
    if (n == 1) motor.p.lfoTrig = v / 127.0; else if (n == 64) motor.pedal(v >= 64); else if (n == 120 || n >= 123) exec.soltaTudo();
  }
}

void Processador::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
  const juce::ScopedNoDenormals semDenormais;
  aplicaParametros();
  {
    const auto r = fila.read(fila.getNumReady());
    r.forEach([this](int i) {
      const auto e = eventos[(size_t) i];
      switch (e.tipo) {
        case Evento::on: exec.notaOn((int) e.v); break;
        case Evento::off: exec.notaOff((int) e.v); break;
        case Evento::pedal: motor.pedal(e.v > 0.5f); break;
        case Evento::bend: motor.p.bend = (double) e.v; break;
        case Evento::trig: motor.p.lfoTrig = (double) e.v; break;
        case Evento::panico: exec.soltaTudo(); break;
      }
    });
  }
  m106::Transporte t; t.bpm = bpmPainel.load(); float informado = 0;
  if (auto* ph = getPlayHead())
    if (const auto pos = ph->getPosition()) {
      if (const auto b = pos->getBpm(); b && *b > 0) { t.bpm = *b; informado = (float) *b; }
      if (const auto q = pos->getPpqPosition()) { t.ppq = *q; t.tocando = pos->getIsPlaying(); }
    }
  bpmHost = informado;

  const int n = buf.getNumSamples(); const double porAmostra = t.bpm / 60 / getSampleRate();
  float* L = buf.getWritePointer(0); float* R = buf.getWritePointer(1); int i = 0;
  auto ate = [&](int fim) { if (fim > i) { exec.processa(L + i, R + i, fim - i, t); t.ppq += (fim - i) * porAmostra; i = fim; } };
  for (const auto m : midi) { ate(juce::jlimit(i, n, m.samplePosition)); aplicaMidi(m.getMessage()); }
  ate(n);

  passoAtual = exec.passoAtual();
  for (int b = 0; b < 2; b++) { juce::uint64 x = 0; for (int j = 0; j < 64; j++) if (exec.soando(b * 64 + j)) x |= (juce::uint64) 1 << j; soando[(size_t) b] = x; }
}

void Processador::envia(Evento e) { fila.write(1).forEach([&](int i) { eventos[(size_t) i] = e; }); }

void Processador::leEstado(const juce::String& json) {
  const auto v = juce::JSON::parse(json);
  canal = juce::jlimit(0, 16, (int) v.getProperty("canal", 0));
  const auto s = v.getProperty("seq", {});
  bpmPainel = juce::jlimit(30.0f, 300.0f, (float) (double) s.getProperty("bpm", 120.0));
  if (const auto* a = s.getProperty("passos", {}).getArray(); a != nullptr && a->size() == 16)
    for (int i = 0; i < 16; i++) {
      const auto& x = a->getReference(i); const auto modo = x.getProperty("m", "n").toString();
      passos[(size_t) i] = juce::jlimit(0, 127, (int) x.getProperty("n", 60)) | ((modo == "p" ? 'p' : modo == "l" ? 'l' : 'n') << 8);
    }
}
void Processador::guardaEstado(const juce::String& json) {
  { const juce::ScopedLock l(trava); if (json == estadoJson) return; estadoJson = json; }
  leEstado(json); updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
}
void Processador::guardaMemorias(const juce::String& json) {
  { const juce::ScopedLock l(trava); if (json == memoriasJson) return; memoriasJson = json; }
  updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
}

void Processador::getStateInformation(juce::MemoryBlock& saida) {
  auto s = apvts.copyState();
  s.setProperty("versao", 1, nullptr); s.setProperty("estado", estado(), nullptr); s.setProperty("memorias", memorias(), nullptr); s.setProperty("largura", larguraJanela.load(), nullptr);
  if (const auto x = s.createXml()) copyXmlToBinary(*x, saida);
}
void Processador::setStateInformation(const void* dados, int tam) {
  const auto x = getXmlFromBinary(dados, tam);
  if (x == nullptr || !x->hasTagName(apvts.state.getType())) return;
  const auto s = juce::ValueTree::fromXml(*x);
  carregado = true;                                        // projeto salvo com o Play ligado espera o Live tocar
  apvts.replaceState(s);
  if (apvts.getRawParameterValue("seq")->load() < 0.5f) carregado = false;
  const auto e = s.getProperty("estado").toString();
  { const juce::ScopedLock l(trava); estadoJson = e; memoriasJson = s.getProperty("memorias").toString(); }
  if (e.isNotEmpty()) leEstado(e);
  larguraJanela = juce::jlimit(660, 1980, (int) s.getProperty("largura", 1155));
  versaoEstado++;
}

juce::AudioProcessorEditor* Processador::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
