// Processador sem janela: valores iniciais, cabos e estado salvo no projeto, MIDI, MANUAL START e POWER.
#include "../../comum/testes/estado.h"
#include "../plugin/Processador.h"
int main() {
  const juce::ScopedJuceInitialiser_GUI ini;
  Processador a; a.prepareToPlay(48000, 480);
  const arp::Parametros fabrica; for (auto& d : a.ficha.defs) if (const auto c = arp::campo(d.id)) { OK(std::abs(le(a, d.id) - (float) (fabrica.*c)) < 1e-4f); }
  OK(anda(a, 0.2) < 1e-3f);
  OK(anda(a, 0.5, notaOn(48)) > 0.02f); OK((a.soando[0].load() >> 48 & 1) == 1); OK(anda(a, 6, notaOff(48)) < 2e-3f);
  // POWER corta a saída; MANUAL START abre os envelopes sem tecla
  auto* m = new juce::DynamicObject(); m->setProperty("t", "manual"); m->setProperty("v", 1); const juce::var aperta(m);
  a.mensagem(aperta); OK(anda(a, 0.5) > 0.02f); poe(a, "power", 0); OK(anda(a, 0.5) < 1e-5f); poe(a, "power", 1); OK(anda(a, 0.5) > 0.02f);
  m->setProperty("v", 0); a.mensagem(aperta); OK(anda(a, 6) < 2e-3f);
  // cabo: a serra do VCO-1 direto no PAN soa sem tecla; jacks que não existem são ignorados
  a.guardaEstado(R"({"cabos":[["v1saw","panIn"],["lixo","panIn"],["v1saw"],["adsr","gate"],7]})"); OK(anda(a, 0.3) > 0.1f);
  for (auto [k, v] : Valores{{"ff", 0.7312f}, {"preRange", 2}, {"pan", -0.24f}, {"tune", 0.5f}, {"tuneOn", 0}, {"hold", 1}, {"pw2", 33.5f}}) poe(a, k, v);
  Processador b; idaEVolta(a, b); b.prepareToPlay(48000, 480); OK(anda(b, 0.3) > 0.1f);
  Processador vazio, c; idaEVolta(vazio, b); OK(anda(b, 6) < 2e-3f);   // carregar um projeto sem cabos tira os que havia
  b.guardaEstado("{quebrado"); OK(anda(b, 0.1) < 2e-3f);
  return fimDoTeste("estado");
}
