// Prioridade da última nota, legato, HOLD, Glide, Decay, Power e pânico.
#include "../../comum/testes/teste.h"
#include "../../comum/Teclas.h"
#include "../motor/Motor.h"
struct Mesa : Medida<mm::Motor> {
  mm::Motor m; comum::Teclas<mm::Motor> e{m};
  Mesa() { m.p.on2 = m.p.on3 = 0; m.p.cutoff = 1; m.p.emph = 0; m.p.lS = 1; m.p.lD = .2; m.aplica(); }
  void anda(double s) { Medida<mm::Motor>::anda(m, s); }
  void poe(double mm::Parametros::*c, double v) { m.p.*c = v; m.aplica(); }
};
int main() {
  using P = mm::Parametros;
  { Mesa x; x.anda(.3); OK(x.nivel < 1e-6); x.e.notaOn(69); x.anda(.5); OK(perto(x.hz, 440)); x.e.notaOn(57); x.anda(.5); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(.5); OK(perto(x.hz, 440)); x.e.notaOff(69); x.anda(.6); OK(x.nivel < 1e-5); }
  { Mesa x; x.m.hold(true); x.e.notaOn(57); x.e.notaOff(57); x.anda(.5); OK(x.nivel > .01); x.e.notaOn(69); x.e.notaOff(69); x.anda(.5); OK(perto(x.hz, 440)); x.m.hold(false); x.anda(.6); OK(x.nivel < 1e-5); }
  { Mesa x; x.poe(&P::glideOn, 1); x.poe(&P::glide, 1); x.e.notaOn(45); x.e.notaOn(69); x.anda(.2); OK(x.hz < 430); x.anda(4); OK(perto(x.hz, 440)); }
  { Mesa x; x.poe(&P::lD, 1); x.poe(&P::decayOn, 0); x.e.notaOn(57); x.anda(.3); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; x.e.notaOn(57); x.poe(&P::power, 0); x.anda(1); OK(x.nivel < 1e-5); x.poe(&P::power, 1); x.anda(.5); OK(x.nivel > .01); x.poe(&P::r1, 4); x.anda(.5); OK(perto(x.hz, 440)); x.poe(&P::bend, 1); x.anda(.5); OK(perto(x.hz, 440 * std::pow(2., 2 / 12.))); }
  { Mesa x; x.e.notaOn(50); x.e.notaOn(50); x.e.notaOff(50); x.anda(.5); OK(x.nivel > .01); x.e.soltaTudo(); x.anda(1); OK(x.nivel < 1e-5); x.e.notaOn(0); x.e.notaOn(127); x.e.soltaTudo(); x.anda(1); OK(x.nivel < 1e-5); }
  for (double fs : {44100., 96000., 192000.}) { Mesa x; x.m.prepara(fs); x.e.notaOn(69); x.Medida<mm::Motor>::anda(x.m, .5, fs); OK(perto(x.hz, 440, 5)); OK(x.nivel > .01 && x.nivel < 1); }
  return fimDoTeste("teclas");
}
