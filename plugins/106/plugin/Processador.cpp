#include "Processador.h"

#include <cmath>

using comum::Tipo;

// Os padrões são a memória de fábrica A11, como na página. A ordem é a de parametro(), abaixo.
static comum::Ficha ficha106() {
  return {"Monza 106", "Monza106", {
    {"lfoRate", "LFO Rate", Tipo::inteiro, 0, 127, 20}, {"lfoDelay", "LFO Delay Time", Tipo::inteiro, 0, 127, 49},
    {"range", "DCO Range", Tipo::opcoes, 0, 2, 0, "16'|8'|4'"}, {"dcoLfo", "DCO LFO", Tipo::inteiro, 0, 127, 0},
    {"pwm", "DCO PWM", Tipo::inteiro, 0, 127, 102}, {"pwmMan", "DCO PWM Mode", Tipo::opcoes, 0, 1, 1, "LFO|MAN"},
    {"pulse", "DCO Pulse", Tipo::chave, 0, 1, 0}, {"saw", "DCO Saw", Tipo::chave, 0, 1, 1},
    {"sub", "DCO Sub", Tipo::inteiro, 0, 127, 0}, {"noise", "DCO Noise", Tipo::inteiro, 0, 127, 0},
    {"hpf", "HPF Freq", Tipo::inteiro, 0, 3, 1},
    {"vcfFreq", "VCF Freq", Tipo::inteiro, 0, 127, 35}, {"vcfRes", "VCF Res", Tipo::inteiro, 0, 127, 13},
    {"envNeg", "VCF Env Polarity", Tipo::opcoes, 0, 1, 0, "+|-"}, {"vcfEnv", "VCF Env", Tipo::inteiro, 0, 127, 58},
    {"vcfLfo", "VCF LFO", Tipo::inteiro, 0, 127, 0}, {"vcfKybd", "VCF Kybd", Tipo::inteiro, 0, 127, 86},
    {"vcaGate", "VCA Mode", Tipo::opcoes, 0, 1, 0, "ENV|GATE"}, {"vcaLevel", "VCA Level", Tipo::inteiro, 0, 127, 108},
    {"envA", "Env Attack", Tipo::inteiro, 0, 127, 3}, {"envD", "Env Decay", Tipo::inteiro, 0, 127, 49},
    {"envS", "Env Sustain", Tipo::inteiro, 0, 127, 45}, {"envR", "Env Release", Tipo::inteiro, 0, 127, 32},
    {"chorus", "Chorus", Tipo::opcoes, 0, 2, 1, "Off|I|II"},
    {"volume", "Volume", Tipo::dezena, 0, 10, 8}, {"porta", "Portamento", Tipo::dezena, 0, 10, 0},
    {"portaOn", "Portamento On", Tipo::chave, 0, 1, 0},
    {"bendDco", "Bender DCO", Tipo::dezena, 0, 10, 1.7f}, {"bendVcf", "Bender VCF", Tipo::dezena, 0, 10, 0}, {"bendLfo", "Bender LFO", Tipo::dezena, 0, 10, 5},
    {"assign", "Assign Mode", Tipo::opcoes, 0, 2, 0, "Poly 1|Poly 2|Unison"},
    {"hold", "Hold", Tipo::chave, 0, 1, 0},
    {"transpose", "Key Transpose", Tipo::inteiro, -12, 12, 0},   // só vale para o teclado da tela, como no aparelho; quem aplica é a página
  }, 1650, 732, 12.0};
}

Processador::Processador() : Base(ficha106()) {}
void Processador::prepareToPlay(double taxa, int) { motor.prepara(taxa); teclas.zera(); }

void Processador::parametro(int i, float v) {
  auto& p = motor.p; const int n = juce::roundToInt(v);
  int* const inteiros[] = {&p.lfoRate, &p.lfoDelay, &p.range, &p.dcoLfo, &p.pwm, &p.pwmMan, &p.pulse, &p.saw, &p.sub, &p.noise, &p.hpf, &p.vcfFreq, &p.vcfRes, &p.envNeg, &p.vcfEnv,
    &p.vcfLfo, &p.vcfKybd, &p.vcaGate, &p.vcaLevel, &p.envA, &p.envD, &p.envS, &p.envR, &p.chorus};
  constexpr int NI = 24; static_assert(sizeof(inteiros) / sizeof(inteiros[0]) == NI);
  if (i < NI) { *inteiros[i] = n; return; }
  switch (i - NI) {
    case 0: p.volume = v / 10.0; break;
    case 1: p.porta = juce::jlimit(0, 127, (int) std::floor(v * 12.7 + 0.5)); break;
    case 2: p.portaOn = n; break;
    case 3: p.bendDco = v / 10.0; break;
    case 4: p.bendVcf = v / 10.0; break;
    case 5: p.bendLfo = v / 10.0; break;
    case 6: if (p.assign != n) { teclas.soltaTudo(); p.assign = n; } break;
    case 7: teclas.hold(n != 0); break;
    default: break;
  }
}

void Processador::mensagem(const juce::var& m) {
  const auto k = m.getProperty("k", {}).toString(); const float v = (float) (double) m.getProperty("v", 0.0);
  if (k == "bend") envia({bend, juce::jlimit(-1.0f, 1.0f, v)}); else if (k == "lfoTrig") envia({trig, juce::jlimit(0.0f, 1.0f, v)});
}

void Processador::evento(const Evento& e) {
  switch (e.tipo) {
    case on: teclas.notaOn((int) e.v); break;
    case off: teclas.notaOff((int) e.v); break;
    case panico: teclas.soltaTudo(); break;
    case bend: motor.p.bend = (double) e.v; break;
    case trig: motor.p.lfoTrig = (double) e.v; break;
    default: break;
  }
}

void Processador::midi(const juce::MidiMessage& m) {
  const int c = canal.load();
  if (m.getChannel() == 0 || (c != 0 && m.getChannel() != c)) return;
  if (m.isNoteOn()) teclas.notaOn(m.getNoteNumber());      // (a) sem sensibilidade ao toque, como no aparelho
  else if (m.isNoteOff()) teclas.notaOff(m.getNoteNumber());
  else if (m.isPitchWheel()) motor.p.bend = (m.getPitchWheelValue() - 8192) / 8192.0;
  else if (m.isController()) {
    const int n = m.getControllerNumber(), v = m.getControllerValue();
    if (n == 1) motor.p.lfoTrig = v / 127.0; else if (n == 64) motor.pedal(v >= 64); else if (n == 120 || n >= 123) teclas.soltaTudo();
  }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
