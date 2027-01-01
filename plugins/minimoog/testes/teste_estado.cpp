// Processador sem janela: valores iniciais, notas, pedal, HOLD, roda e projeto salvo.
#include "../../comum/testes/estado.h"
#include "../plugin/Processador.h"
int main() {
  const juce::ScopedJuceInitialiser_GUI ini; using M = juce::MidiMessage; (void) sizeof(M);
  Processador a; prepara(a);
  const mm::Parametros P; for (auto& d : a.ficha.defs) if (const auto c = mm::campo(d.id)) OK(std::abs(d.padrao - (float) (P.*c)) < 1e-6f); else OK(juce::String(d.id) == "hold");
  OK(a.ficha.defs.size() == 46);
  OK(anda(a, 0.2) < 1e-6f); OK(anda(a, 0.3, notaOn(48)) > 0.01f); OK((a.soando[0].load() >> 48 & 1) == 1); OK(anda(a, 3, notaOff(48)) < 1e-4f); OK((a.soando[0].load() >> 48 & 1) == 0);
  anda(a, 0.1, uma(M::controllerEvent(1, 64, 127))); anda(a, 0.1, notaOn(50)); OK(anda(a, 1, notaOff(50)) > 0.01f); OK(anda(a, 3, uma(M::controllerEvent(1, 64, 0))) < 1e-4f);
  poe(a, "hold", 1); anda(a, 0.1, notaOn(50)); OK(anda(a, 1, notaOff(50)) > 0.01f); poe(a, "hold", 0); OK(anda(a, 3) < 1e-4f);
  anda(a, 0.1, notaOn(50)); anda(a, 0.1, uma(M::pitchWheel(1, 16383))); OK(anda(a, 3, uma(M::allNotesOff(1))) < 1e-4f);
  for (auto [k, v] : Valores{{"cutoff", 0.317f}, {"w3", 5}, {"r1", 0}, {"modA", 1}, {"a440", 1}}) poe(a, k, v);
  Processador b; idaEVolta(a, b); Processador vazio, c; idaEVolta(vazio, c);
  return fimDoTeste("estado");
}
