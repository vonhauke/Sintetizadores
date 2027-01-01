// Polifonia, roubo da nota mais antiga, SOLO, pedal, Hold, pânico e notas repetidas.
#include "../../comum/testes/teste.h"
#include "../../comum/Teclas.h"
#include "../motor/Motor.h"
using namespace cz;
struct Mesa : Medida<Motor> { Motor m; comum::Teclas<Motor> e{m}; void anda(double s) { Medida<Motor>::anda(m, s); } };
int main() {
  { Mesa x; x.e.notaOn(69); x.anda(1); OK(x.nivel > 0.01); OK(perto(x.hz, 440)); x.e.notaOn(57); x.e.notaOff(69); x.anda(1); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; for (int i = 0; i < 9; i++) x.e.notaOn(69 - i); for (int i = 1; i < 9; i++) x.e.notaOff(69 - i); x.anda(2); OK(x.nivel < 1e-5); }   // a nona nota roubou a primeira
  { Mesa x; x.m.p.solo = 1; x.e.notaOn(57); x.e.notaOn(69); x.anda(1); OK(perto(x.hz, 440)); x.e.notaOff(69); x.anda(1); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; x.m.pedal(true); x.e.notaOn(57); x.e.notaOff(57); x.anda(1); OK(x.nivel > 0.01); x.m.pedal(false); x.anda(1); OK(x.nivel < 1e-5); }
  // soltar o pedal não pode soltar a nota nova que ficou com a voz roubada
  { Mesa x; x.m.pedal(true); x.e.notaOn(40); x.e.notaOff(40); for (int i = 0; i < 8; i++) x.e.notaOn(57 + i); for (int i = 1; i < 8; i++) x.e.notaOff(57 + i); x.m.pedal(false); x.anda(1); OK(perto(x.hz, 220)); }
  { Mesa x; x.e.hold(true); x.e.notaOn(57); x.e.notaOff(57); x.anda(1); OK(x.nivel > 0.01); x.e.hold(false); x.anda(1); OK(x.nivel < 1e-5); }
  { Mesa x; x.e.notaOn(57); x.e.notaOn(57); x.e.notaOff(57); x.anda(1); OK(x.nivel > 0.01); x.e.soltaTudo(); x.anda(1); OK(x.nivel < 1e-5); x.e.notaOff(57); x.e.notaOn(57); x.anda(1); OK(x.nivel > 0.01); }
  return fimDoTeste("teclas");
}
