// Alocação, HOLD, arpejador interno e no andamento do Live, notas repetidas e pânico.
#include "../../comum/testes/teste.h"
#include "../../comum/Teclas.h"
#include "../motor/Motor.h"
using namespace jup;
struct Mesa : Medida<Motor> {
  Motor m; comum::Teclas<Motor> e{m};
  Mesa() { for (auto& p : m.patch) { p.v1Wave = 1; p.mix = 0; p.cut = 10; p.r2 = 1; } m.afina(); }
  void anda(double s) { Medida<Motor>::anda(m, s); }
};
int main() {
  { Mesa x; x.e.notaOn(69); x.anda(1); OK(x.nivel > 0.01); OK(perto(x.hz, 440)); x.e.notaOff(69); x.anda(1); OK(x.nivel < 1e-5); }
  // nove notas em WHOLE: a nona não soa (a), e soltar tudo silencia
  { Mesa x; for (int i = 0; i < 9; i++) x.e.notaOn(40 + i); for (int i = 0; i < 8; i++) x.e.notaOff(40 + i); x.anda(1); OK(x.nivel < 1e-5); x.e.notaOff(48); x.e.notaOn(69); x.anda(1); OK(perto(x.hz, 440)); }
  for (int a = 0; a < 4; a++) for (int k = 0; k < 3; k++) {
    Mesa x; x.m.poe(&Global::keyMode, k); x.m.patch[0].assign = x.m.patch[1].assign = a;
    for (int n : {48, 55, 69, 72}) x.e.notaOn(n); x.anda(1); OK(x.nivel > 0.01); for (int n : {55, 72, 48, 69}) x.e.notaOff(n); x.anda(1); OK(x.nivel < 1e-5);
    x.m.poe(&Global::holdU, 1); x.m.poe(&Global::holdL, 1); x.e.notaOn(50); x.e.notaOff(50); x.anda(1); OK(x.nivel > 0.01); x.m.poe(&Global::holdU, 0); x.m.poe(&Global::holdL, 0); x.anda(1); OK(x.nivel < 1e-5);
  }
  // SOLO: a mais grave vale
  { Mesa x; x.m.patch[0].assign = 2; x.e.notaOn(69); x.e.notaOn(57); x.anda(1); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(1); OK(perto(x.hz, 440)); }
  // arpejador: HOLD prende, soltar o HOLD para
  { Mesa x; x.m.patch[0].assign = 1; x.m.poe(&Global::arpMode, 1); x.m.poe(&Global::arpRange, 1); x.m.poe(&Global::holdU, 1); x.e.notaOn(69); x.e.notaOff(69); x.anda(2); OK(x.nivel > 0.01);
    x.m.poe(&Global::holdU, 0); x.m.soltaArpPreso(); x.anda(1); OK(x.nivel < 1e-5); }
  // arpejador no andamento do Live: parado não toca; andando, um passo por unidade do relógio
  { Mesa x; x.m.patch[0].assign = 1; x.m.poe(&Global::arpMode, 1); x.m.poe(&Global::arpRange, 1); x.m.poe(&Global::arpExt, 1); x.e.notaOn(69); x.anda(1); OK(x.nivel < 1e-5);
    float L[480], R[480]; int ataques = 0; bool mudo = true; const double inc = 2.0 / 48000;
    for (int b = 0; b < 300; b++) { x.m.relogio(b * 480 * inc, inc); x.m.processa(L, R, 480); double s = 0; for (float v : L) s += v * v; const bool m = s < 1e-4; if (mudo && !m) ataques++; mudo = m; }
    OK(ataques == 6); }
  { Mesa x; x.e.notaOn(50); x.e.notaOn(50); x.e.notaOff(50); x.anda(1); OK(x.nivel > 0.01); x.e.soltaTudo(); x.anda(1); OK(x.nivel < 1e-5); x.e.notaOff(50); x.e.notaOn(50); x.anda(1); OK(x.nivel > 0.01); }
  return fimDoTeste("teclas");
}
