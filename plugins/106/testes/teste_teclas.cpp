// Hold, pânico e notas repetidas.
#include <cmath>
#include <cstdio>
#include <vector>
#include "../motor/Motor.h"
#include "../../comum/Teclas.h"
using namespace m106;

static int falhas = 0;
#define OK(c) do { if (!(c)) { falhas++; std::printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)

struct Mesa {
  Motor m; comum::Teclas<Motor> e{m}; double fs = 48000;
  Mesa() {
    m.p.envS = 100; m.p.envR = 0; m.p.vcaGate = 0; m.prepara(fs);
  }
  double nivel = 0;                                        // RMS do último décimo de segundo
  void anda(double seg) {
    constexpr int b = 256; std::vector<float> L(b), R(b); double soma = 0; int q = 0; const int N = (int) (seg * fs) / b;
    for (int i = 0; i < N; i++) {
      m.processa(L.data(), R.data(), b);
      if (i * b / fs > seg - 0.1) { for (float x : L) soma += x * x; q += b; }
    }
    nivel = q ? std::sqrt(soma / q) : 0;
  }
};

int main() {
  { Mesa x; x.e.notaOn(60); x.anda(0.5); OK(x.nivel > 0.01); x.e.notaOff(60); x.anda(0.5); OK(x.nivel < 1e-4); }
  { Mesa x; x.e.notaOn(60); x.anda(0.2); x.e.soltaTudo(); x.anda(0.5); OK(x.nivel < 1e-4); }                                   // pânico corta mesmo com o envelope sustentando
  { Mesa x; x.e.hold(true); x.e.notaOn(60); x.e.notaOff(60); x.anda(0.5); OK(x.nivel > 0.01); x.e.hold(false); x.anda(0.5); OK(x.nivel < 1e-4); }
  { Mesa x; x.e.notaOn(60); x.e.hold(true); x.e.hold(false); x.anda(0.3); OK(x.nivel > 0.01); x.e.notaOff(60); x.anda(0.5); OK(x.nivel < 1e-4); }   // tecla ainda apertada continua
  { Mesa x; x.e.notaOn(60); x.e.notaOn(60); x.e.notaOff(60); x.anda(0.3); OK(x.nivel > 0.01); x.e.notaOff(60); x.anda(0.5); OK(x.nivel < 1e-4); }   // mesma nota pela tela e pelo MIDI
  { Mesa x; x.m.p.assign = 0; x.e.notaOn(60); x.e.notaOn(64); x.anda(0.2); x.e.soltaTudo(); x.m.p.assign = 2; x.m.atualiza(); x.e.notaOff(60); x.e.notaOff(64); x.anda(0.5); OK(x.nivel < 1e-4); }   // troca do modo de vozes
  std::printf(falhas ? "%d falha(s)\n" : "execução: tudo certo\n", falhas); return falhas ? 1 : 0;
}
