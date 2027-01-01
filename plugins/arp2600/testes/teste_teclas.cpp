// Prioridade da nota mais grave, Hold, pânico, trigger único e notas repetidas.
#include "../../comum/testes/teste.h"
#include "../../comum/Teclas.h"
#include "../motor/Motor.h"
using namespace arp;
struct Mesa : Medida<Motor> {
  Motor m; comum::Teclas<Motor> e{m};
  Mesa() { auto& p = m.p; p.fa2 = 0; p.fa3 = 0; p.fa4 = 0.7; p.f3 = p.f1; p.ff = 1; p.res = 0; p.fc2 = 0; p.revL = p.revR = 0; p.arR = 0; m.atualiza(); }
  void anda(double s) { Medida<Motor>::anda(m, s); }
};
int main() {
  // VCO-3 em dó grave (65,4 Hz) com 0 V na nota 36: nota 57 = 220 Hz
  { Mesa x; x.e.notaOn(57); x.anda(1); OK(x.nivel > 0.01); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-3); }
  { Mesa x; x.e.notaOn(57); x.e.notaOn(69); x.anda(1); OK(perto(x.hz, 220)); x.e.notaOn(45); x.anda(1); OK(perto(x.hz, 110)); x.e.notaOff(45); x.anda(1); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(1); OK(perto(x.hz, 440)); }
  { Mesa x; x.e.hold(true); x.e.notaOn(57); x.e.notaOff(57); x.anda(1); OK(x.nivel > 0.01); x.e.hold(false); x.anda(1); OK(x.nivel < 1e-3); }
  { Mesa x; x.e.notaOn(57); x.e.notaOn(57); x.e.notaOff(57); x.anda(1); OK(x.nivel > 0.01); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-3); }
  { Mesa x; x.e.notaOn(57); x.anda(1); x.e.soltaTudo(); x.anda(1); OK(x.nivel < 1e-3); x.e.notaOff(57); x.e.notaOn(57); x.anda(1); OK(x.nivel > 0.01); }
  // jacks: os de saída e entrada ao mesmo tempo, os que só têm um lado e os que não existem
  OK(saida("mult3") == S::mult && entrada("mult3") == E::mult3_i && saida("swA") == S::swA && entrada("swA") == E::swA_i);
  OK(entrada("adsr") < 0 && saida("preIn") < 0 && saida("zero") < 0 && saida("mult5") < 0 && entrada("") < 0 && entrada("mult") < 0 && saida("") < 0);
  return fimDoTeste("teclas");
}
