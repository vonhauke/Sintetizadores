// 16 vozes, pedal, mono, velocidade, portamento e pânico.
#include "../../comum/testes/teste.h"
#include "../../comum/Teclas.h"
#include "../motor/Motor.h"
using namespace dx;
struct Mesa : Medida<Motor> {
  Motor m; comum::Teclas<Motor> e{m};
  Mesa() {                                                 // uma senoide que para logo ao soltar
    for (auto& o : m.p.op) { o = {{99, 99, 99, 99}, {99, 99, 99, 0}, 39, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 7}; }
    m.p.op[0].ol = 99; m.p.alg = 0; m.p.fb = 0; m.p.lfoPmd = m.p.lfoAmd = 0; m.p.tr = 24; for (int i = 0; i < 4; i++) { m.p.pr[i] = 99; m.p.pl[i] = 50; }
  }
  void anda(double s) { Medida<Motor>::anda(m, s); }
};
int main() {
  { Mesa x; x.e.notaOn(69); x.anda(1); OK(x.nivel > 0.01); OK(perto(x.hz, 440)); x.e.notaOff(69); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; for (int i = 0; i < 20; i++) x.e.notaOn(40 + i); x.anda(1); for (int i = 0; i < 20; i++) x.e.notaOff(40 + i); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; x.m.pedal(true); x.e.notaOn(69); x.e.notaOff(69); x.anda(1); OK(x.nivel > 0.01); x.e.notaOn(69); x.e.notaOff(69); x.m.pedal(false); x.anda(1); OK(x.nivel < 1e-5); }
  // mono: soltar a última volta para a anterior
  { Mesa x; x.m.g.mono = 1; x.e.notaOn(57); x.e.notaOn(69); x.anda(1); OK(perto(x.hz, 440)); x.e.notaOff(69); x.anda(1); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; x.m.p.op[0].kvs = 7; x.e.notaOn(69, 20); x.anda(1); const double fraco = x.nivel; x.e.notaOff(69); x.anda(1); x.e.notaOn(69, 127); x.anda(1); OK(x.nivel > 3 * fraco); }
  { Mesa x; x.m.g.bend = 1; x.m.g.bendRange = 12; x.e.notaOn(57); x.anda(1); OK(perto(x.hz, 440)); }
  { Mesa x; x.e.notaOn(50); x.e.notaOn(50); x.e.notaOff(50); x.anda(1); OK(x.nivel > 0.01); x.e.soltaTudo(); x.anda(1); OK(x.nivel < 1e-5); x.e.notaOff(50); x.e.notaOn(50); x.anda(1); OK(x.nivel > 0.01); }
  return fimDoTeste("teclas");
}
