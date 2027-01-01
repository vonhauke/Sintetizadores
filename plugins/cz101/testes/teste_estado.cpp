// Processador sem janela: valores iniciais, memórias e segundo timbre salvos no projeto, MIDI e POWER.
#include "../../comum/testes/estado.h"
#include "../plugin/Processador.h"
int main() {
  const juce::ScopedJuceInitialiser_GUI ini;
  Processador a; a.prepareToPlay(48000, 480);
  OK(anda(a, 0.2) < 1e-6f); OK(anda(a, 0.5, notaOn(48)) > 0.05f); OK((a.soando[0].load() >> 48 & 1) == 1); OK(anda(a, 3, notaOff(48)) < 1e-4f);
  poe(a, "power", 0); OK(anda(a, 0.5, notaOn(48)) < 1e-6f); anda(a, 0.1, notaOff(48)); poe(a, "power", 1);
  // pedal do MIDI
  anda(a, 0.2, uma(juce::MidiMessage::controllerEvent(1, 64, 127))); anda(a, 0.2, notaOn(50)); OK(anda(a, 2, notaOff(50)) > 0.05f); OK(anda(a, 3, uma(juce::MidiMessage::controllerEvent(1, 64, 0))) < 1e-4f);
  // segundo timbre: com as duas linhas em nível 0 o TONE MIX soa mais baixo do que com o de fábrica
  poe(a, "lineSel", 0); for (int n = 1; n <= 8; n++) poe(a, ("l1dcaL" + juce::String(n)).toRawUTF8(), 0); OK(anda(a, 0.4, notaOn(48)) < 1e-4f); anda(a, 2, notaOff(48));
  poe(a, "mix", 1); OK(anda(a, 0.4, notaOn(48)) > 0.05f); anda(a, 2, notaOff(48));
  juce::StringArray zero; for (int i = 0; i < cz::NT; i++) zero.add(i == 13 || i == 71 ? "0" : "1"); const juce::String comTom2 = "{\"banco\":\"int\",\"slot\":3,\"tom2\":[" + zero.joinIntoString(",") + "]}";
  a.guardaEstado(comTom2); a.guardaMemorias(R"({"int":[],"car":[]})");
  for (auto [k, v] : Valores{{"l2dcwR3", 77}, {"detS", 0}, {"oct", -1}, {"l1dcoSus", 4}, {"vol", 0.33f}, {"master", -45}}) poe(a, k, v);
  Processador b; idaEVolta(a, b); b.prepareToPlay(48000, 480); OK(std::abs(le(b, "l2dcwR3") - 77) < 0.01f);
  b.guardaEstado("{quebrado"); b.guardaEstado(R"({"tom2":[1,2,3]})"); OK(anda(b, 0.4, notaOn(48)) < 1.0f);
  Processador vazio, c; idaEVolta(vazio, c);
  return fimDoTeste("estado");
}
