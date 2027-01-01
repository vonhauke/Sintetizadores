// Processador sem janela: valores iniciais, projeto salvo, pedal, roda, POWER e troca de modo com nota presa.
#include "../../comum/testes/estado.h"
#include "../plugin/Processador.h"
int main() {
  const juce::ScopedJuceInitialiser_GUI ini; using M = juce::MidiMessage;
  Processador a; a.prepareToPlay(48000, 480);
  const jup::Patch P; for (auto& d : a.ficha.defs) if (const auto c = jup::campoPatch(d.id + 1)) OK(std::abs(d.padrao - (float) (P.*c)) < 1e-6f);
  const jup::Global G; for (auto& d : a.ficha.defs) if (const auto c = jup::campoGlobal(d.id)) OK(std::abs(d.padrao - (float) (G.*c)) < 1e-6f);
  OK(a.ficha.defs.size() == 2 * 51 + 14);
  OK(anda(a, 0.2) < 1e-6f); OK(anda(a, 0.5, notaOn(48)) > 0.02f); OK((a.soando[0].load() >> 48 & 1) == 1); OK(anda(a, 3, notaOff(48)) < 1e-4f);
  poe(a, "power", 0); OK(anda(a, 0.5, notaOn(48)) < 1e-6f); anda(a, 0.1, notaOff(48)); poe(a, "power", 1);
  for (int km : {0, 1, 2}) { poe(a, "keyMode", (float) km); anda(a, 0.1, uma(M::controllerEvent(1, 64, 127))); anda(a, 0.1, notaOn(50)); OK(anda(a, 2, notaOff(50)) > 0.02f); OK(anda(a, 3, uma(M::controllerEvent(1, 64, 0))) < 1e-4f); }
  // trocar o modo de alocação com a tecla presa não deixa a nota soando
  poe(a, "keyMode", 0); for (int de : {0, 2, 3}) { poe(a, "uassign", (float) de); anda(a, 0.3, notaOn(60)); poe(a, "uassign", (float) ((de + 2) % 4)); anda(a, 0.1); OK(anda(a, 3, notaOff(60)) < 1e-4f); }
  a.guardaEstado(R"({"edit":1,"num":{"u":5,"l":19}})"); a.guardaMemorias(R"({"mem":[],"pre":[]})");
  for (auto [k, v] : Valores{{"ucut", 3.217f}, {"lcut", 8.1f}, {"lv2Fine", -0.35f}, {"keyMode", 2}, {"split", 71}, {"lassign", 3}, {"arpMode", 4}, {"tune", 0.4f}}) poe(a, k, v);
  Processador b; idaEVolta(a, b); OK(std::abs(le(b, "ucut") - 3.217f) < 1e-3f);
  Processador vazio, c; idaEVolta(vazio, c);
  return fimDoTeste("estado");
}
