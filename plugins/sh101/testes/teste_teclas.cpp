// Prioridade da última nota, HOLD, transposição, arpejador livre e no andamento do Live, disparo pelo LFO e pânico.
#include "../../comum/testes/teste.h"
#include "../../comum/Teclas.h"
#include "../motor/Motor.h"
struct Mesa : Medida<sh::Motor> {
  sh::Motor m; comum::Teclas<sh::Motor> e{m};
  Mesa() { m.p.sub = 0; m.p.saw = 1; m.p.vcfFreq = 1; m.p.vcfRes = 0; m.p.vcaMode = 1; m.aplica(); }
  void anda(double s) { Medida<sh::Motor>::anda(m, s); }
  void poe(double sh::Parametros::*c, double v) { m.p.*c = v; m.aplica(); }
  int ataques(double s, double passo) {                    // quantas vezes o som começa; o relógio anda `passo` semicolcheias por amostra
    float L[480], R[480]; int q = 0; bool mudo = true; for (int b = 0; b < (int) (s * 100); b++) { if (passo > 0) m.relogio(true, b * 480 * passo, passo); m.processa(L, R, 480); double e2 = 0; for (float v : L) e2 += v * v; const bool z = e2 < 1e-4; if (mudo && !z) q++; mudo = z; } return q;
  }
};
int main() {
  using P = sh::Parametros;
  { Mesa x; x.anda(.3); OK(x.nivel < 1e-6); x.e.notaOn(69); x.anda(.5); OK(perto(x.hz, 440)); x.e.notaOn(57); x.anda(.5); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(.5); OK(perto(x.hz, 440)); x.e.notaOff(69); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; x.m.hold(true); x.e.notaOn(57); x.e.notaOff(57); x.anda(.5); OK(x.nivel > .01); x.e.notaOn(69); x.e.notaOff(69); x.anda(.5); OK(perto(x.hz, 440)); x.m.hold(false); x.anda(1); OK(x.nivel < 1e-5); }
  // mudar a transposição com a tecla presa não a deixa soando
  { Mesa x; x.e.notaOn(57); x.poe(&P::transpose, 0); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-5); x.e.notaOn(57); x.anda(.5); OK(perto(x.hz, 440)); x.e.notaOff(57); }
  // arpejador: preso ao Live, uma nota por semicolcheia; parado, no mesmo andamento
  { Mesa x; x.poe(&P::arp, 1); x.e.notaOn(57); x.e.notaOn(60); const double passo = 8. / 48000; const int a = x.ataques(2, passo); OK(a == 16); x.m.relogio(false, 0, passo); const int l = x.ataques(2, 0); OK(l >= 15 && l <= 17); x.e.notaOff(57); x.e.notaOff(60); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; x.poe(&P::arp, 2); x.m.relogio(false, 0, 8. / 48000); x.m.hold(true); x.e.notaOn(57); x.e.notaOff(57); OK(x.ataques(1, 0) >= 7); x.m.hold(false); x.anda(1); OK(x.nivel < 1e-5); x.e.notaOn(57); x.poe(&P::arp, 0); x.anda(1); OK(x.nivel < 1e-5); x.e.notaOff(57); x.e.notaOn(57); x.anda(.5); OK(x.nivel > .01); }
  { Mesa x; x.poe(&P::trig, 2); x.poe(&P::vcaMode, 0); x.poe(&P::S, 0); x.poe(&P::D, .1); x.poe(&P::R, 0); x.poe(&P::lfoRate, std::log2(50.) / 8.2); x.e.notaOn(57); const int a = x.ataques(2, 0); OK(a >= 9 && a <= 11); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; x.e.notaOn(50); x.e.notaOn(50); x.e.notaOff(50); x.anda(.5); OK(x.nivel > .01); x.e.soltaTudo(); x.anda(1); OK(x.nivel < 1e-5); x.e.notaOn(0); x.e.notaOn(127); x.poe(&P::transpose, 2); x.e.notaOn(1); x.e.soltaTudo(); x.anda(1); OK(x.nivel < 1e-5); }
  for (double fs : {44100., 96000., 192000.}) { Mesa x; x.m.prepara(fs); x.e.notaOn(69); x.Medida<sh::Motor>::anda(x.m, .5, fs); OK(perto(x.hz, 440, 5)); OK(x.nivel > .01 && x.nivel < 1); }
  return fimDoTeste("teclas");
}
