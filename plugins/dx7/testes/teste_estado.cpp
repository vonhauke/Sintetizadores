// Processador sem janela: valores iniciais, memórias salvas no projeto, controles MIDI e operadores desligados.
#include "../../comum/testes/estado.h"
#include "../plugin/Processador.h"
int main() {
  const juce::ScopedJuceInitialiser_GUI ini; using M = juce::MidiMessage;
  Processador a; a.prepareToPlay(48000, 480);
  const dx::Patch P = dx::inicial(); OK(a.ficha.defs.size() == (size_t) dx::NP + 8 + 16 + 4 + 2 + 6);
  for (int i = 0; i < dx::NP; i++) OK(juce::roundToInt(le(a, a.ficha.defs[(size_t) i].id)) == reinterpret_cast<const int*>(&P)[i]);
  OK(juce::String(a.ficha.defs[16].id) == "op1ol"); OK(a.apvts.getParameter("op1det")->getText(a.apvts.getParameter("op1det")->convertTo0to1(8), 20) == "+1"); OK(a.apvts.getParameter("op1bp")->getText(a.apvts.getParameter("op1bp")->convertTo0to1(39), 20) == "C3");
  OK(anda(a, 0.2) < 1e-6f); const float forte = anda(a, 0.3, notaOn(60, 1.0f)); OK(forte > 0.02f); OK((a.soando[0].load() >> 60 & 1) == 1); OK(anda(a, 3, notaOff(60)) < 1e-4f);
  OK(anda(a, 0.3, notaOn(60, 0.2f)) < forte); anda(a, 3, notaOff(60));
  for (int i = 1; i <= 6; i++) poe(a, ("opOn" + juce::String(i)).toRawUTF8(), 0); OK(anda(a, 0.3, notaOn(60)) < 1e-5f); anda(a, 1, notaOff(60));
  for (int i = 1; i <= 6; i++) poe(a, ("opOn" + juce::String(i)).toRawUTF8(), 1); OK(anda(a, 0.3, notaOn(60)) > 0.02f); anda(a, 3, notaOff(60));
  // pedal do MIDI e Hold do painel se somam
  poe(a, "hold", 1); anda(a, 0.1, uma(M::controllerEvent(1, 64, 127))); anda(a, 0.1, notaOn(60)); OK(anda(a, 0.3, notaOff(60)) > 0.01f); poe(a, "hold", 0); OK(anda(a, 0.1) > 0.01f); OK(anda(a, 3, uma(M::controllerEvent(1, 64, 0))) < 1e-4f);
  // passar para MONO com um acorde preso não deixa nota soando
  anda(a, 0.1, notaOn(60)); anda(a, 0.1, notaOn(64)); poe(a, "mono", 1); anda(a, 0.1); anda(a, 0.1, notaOff(60)); OK(anda(a, 2, notaOff(64)) < 1e-4f);
  a.guardaEstado(R"({"banco":"cart","cur":7,"nome":"MEU SOM"})"); a.guardaMemorias(R"({"mem":[],"cart":[]})");
  for (auto [k, v] : Valores{{"op6det", 14}, {"alg", 31}, {"tr", 0}, {"lfoW", 5}, {"vol", 0.33f}, {"tune", -75}, {"atBias", 1}, {"foot", 0.5f}, {"opOn3", 0}}) poe(a, k, v);
  Processador b; idaEVolta(a, b); OK(std::abs(le(b, "op6det") - 14) < 0.01f); Processador vazio, c; idaEVolta(vazio, c);
  return fimDoTeste("estado");
}
