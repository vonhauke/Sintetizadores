// Peças dos testes de teclas e de estado.
#pragma once
#include <cmath>
#include <cstdio>
#include <memory>
static int falhas = 0;
#define OK(c) do { if (!(c)) { falhas++; std::printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
inline int fimDoTeste(const char* nome) { if (falhas) std::printf("%d falha(s)\n", falhas); else std::printf("%s: tudo certo\n", nome); return falhas ? 1 : 0; }

// nível e frequência (cruzamentos por zero) do último meio segundo, só do canal esquerdo
template <class M> struct Medida {
  double nivel = 0, hz = 0;
  void anda(M& m, double seg, double fs = 48000) {
    float L[64], R[64]; double soma = 0; int q = 0, cruza = 0; float ant = 0; const int N = (int) (seg * fs / 64), de = N - (int) (fs / 128);
    for (int i = 0; i < N; i++) { m.processa(L, R, 64); if (i >= de) for (float x : L) { soma += (double) x * x; q++; if (ant < 0 && x >= 0) cruza++; ant = x; } }
    nivel = std::sqrt(soma / q); hz = cruza * fs / q;
  }
};
inline bool perto(double a, double b, double folga = 3) { return std::abs(a - b) < folga; }
