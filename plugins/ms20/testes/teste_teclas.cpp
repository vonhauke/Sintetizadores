// Prioridade da nota mais aguda, Hold, pânico e notas repetidas.
#include <cmath>
#include <cstdio>
#include "../motor/Motor.h"
#include "../../comum/Teclas.h"
using namespace ms20;

static int falhas = 0;
#define OK(c) do { if (!(c)) { falhas++; std::printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)

struct Mesa {
  Motor m; comum::Teclas<Motor> e{m}; double nivel = 0, hz = 0;
  Mesa() { auto& p = m.p; p.vco1Wave = 1; p.lvl2 = 0; p.lvl1 = 5; p.lpCut = 10; p.lpPeak = 0; p.lpEg2 = 0; p.eg2Sustain = 10; p.eg2Release = 0; m.atualiza(); }
  void anda(double seg) {                                  // nível e frequência do último meio segundo
    float L[64], R[64]; double soma = 0; int q = 0, cruza = 0; float ant = 0; const int N = (int) (seg * 750);
    for (int i = 0; i < N; i++) { m.processa(L, R, 64); if (i >= N - 375) for (float x : L) { soma += x * x; q++; if (ant < 0 && x >= 0) cruza++; ant = x; } }
    nivel = std::sqrt(soma / q); hz = cruza * 48000.0 / q;
  }
};
static bool perto(double a, double b) { return std::abs(a - b) < 3; }

int main() {
  { Mesa x; x.e.notaOn(57); x.anda(1); OK(x.nivel > 0.01); OK(perto(x.hz, 220)); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-4); }   // 8': nota 57 = 220 Hz
  { Mesa x; x.e.notaOn(57); x.e.notaOn(69); x.anda(1); OK(perto(x.hz, 440)); x.e.notaOn(45); x.anda(1); OK(perto(x.hz, 440)); x.e.notaOff(69); x.anda(1); OK(perto(x.hz, 220)); }
  { Mesa x; x.e.hold(true); x.e.notaOn(57); x.e.notaOff(57); x.anda(1); OK(x.nivel > 0.01); x.e.hold(false); x.anda(1); OK(x.nivel < 1e-4); }
  { Mesa x; x.e.notaOn(57); x.e.notaOn(57); x.e.notaOff(57); x.anda(1); OK(x.nivel > 0.01); x.e.notaOff(57); x.anda(1); OK(x.nivel < 1e-4); }
  { Mesa x; x.e.notaOn(57); x.anda(1); x.e.soltaTudo(); x.anda(1); OK(x.nivel < 1e-4); x.e.notaOff(57); x.e.notaOn(57); x.anda(1); OK(x.nivel > 0.01); }
  std::printf(falhas ? "%d falha(s)\n" : "teclas: tudo certo\n", falhas); return falhas ? 1 : 0;
}
