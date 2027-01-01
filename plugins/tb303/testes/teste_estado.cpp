// Processador sem janela: valores iniciais, notas, pânico e projeto salvo.
#include "../../comum/testes/estado.h"
#include "../plugin/Processador.h"
int main() {
  const juce::ScopedJuceInitialiser_GUI ini; using M = juce::MidiMessage; (void) sizeof(M);
  Processador a; prepara(a);
  const tb::Parametros P; for (auto& d : a.ficha.defs) if (const auto c = tb::campo(d.id)) OK(std::abs(d.padrao - (float) (P.*c)) < 1e-6f); else OK(juce::String(d.id) == "hold");
  OK(a.ficha.defs.size() == 8);
  OK(anda(a, 0.2) < 1e-6f); OK(anda(a, 0.3, notaOn(48)) > 0.01f); OK((a.soando[0].load() >> 48 & 1) == 1); OK(anda(a, 3, notaOff(48)) < 1e-4f); OK((a.soando[0].load() >> 48 & 1) == 0);
  anda(a, 0.1, notaOn(50, 1.0f)); OK(anda(a, 1, uma(M::allNotesOff(1))) < 1e-4f);
  for (auto [k, v] : Valores{{"cutoff", 0.317f}, {"wave", 1}, {"accent", 0.9f}}) poe(a, k, v);
  Processador b; idaEVolta(a, b); Processador vazio, c; idaEVolta(vazio, c);
  return fimDoTeste("estado");
}
