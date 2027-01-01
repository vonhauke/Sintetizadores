// Notas soltas, ligadas (slide), acento, tecla repetida e pânico.
#include "../../comum/testes/teste.h"
#include "../../comum/Teclas.h"
#include "../motor/Motor.h"
struct Mesa : Medida<tb::Motor> {
  tb::Motor m; comum::Teclas<tb::Motor> e{m};
  Mesa() { m.p.cutoff = 1; m.p.reso = 0; m.aplica(); }
  void anda(double s) { Medida<tb::Motor>::anda(m, s); }
};
int main() {
  { Mesa x; x.anda(.3); OK(x.nivel < 1e-6); x.e.notaOn(57); x.anda(.5); OK(x.nivel > .01); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(.6); OK(x.nivel < 1e-5); }
  // ligada: desliza até a nova e volta à anterior; só silencia ao soltar a última
  { Mesa x; x.e.notaOn(45); x.anda(.3); x.e.notaOn(57); x.anda(.6); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(.6); OK(x.nivel > .005); OK(perto(x.hz, 110)); x.e.notaOff(45); x.anda(.6); OK(x.nivel < 1e-5); }
  { Mesa x; x.e.notaOn(45); x.e.notaOn(57); x.e.notaOff(45); x.anda(.6); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(.6); OK(x.nivel < 1e-5); }
  { Mesa a, b; a.e.notaOn(45, tb::ACENTO - 1); b.e.notaOn(45, tb::ACENTO); a.anda(.1); b.anda(.1); OK(b.nivel > a.nivel * 1.05); }
  { Mesa x; x.e.notaOn(50); x.e.notaOn(50); x.e.notaOff(50); x.anda(.5); OK(x.nivel > .01); x.e.soltaTudo(); x.anda(.6); OK(x.nivel < 1e-5); x.e.notaOff(50); x.e.notaOn(57); x.anda(.5); OK(perto(x.hz, 220)); }
  for (double fs : {44100., 96000., 192000.}) { Mesa x; x.m.prepara(fs); x.e.notaOn(69); x.Medida<tb::Motor>::anda(x.m, .5, fs); OK(perto(x.hz, 440, 5)); OK(x.nivel > .01 && x.nivel < 1); }
  return fimDoTeste("teclas");
}
