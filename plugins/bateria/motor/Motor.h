// As quatro baterias de bateria/index.html. Cada toque é uma voz nova, que soa por cima das anteriores, como na página.
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <vector>
#include "Nos.h"
#include "Relogio.h"
#include "Tabela.h"

namespace bt {

constexpr int NM = 4, NS = 15, PASSOS = 16, VOZES = 64;
int somDaNota(int maquina, int nota);                      // mapa General MIDI; -1 se a máquina não tem a peça

// Envelope feito de quedas exponenciais marcadas no tempo, com uma subida reta opcional no começo.
class Env {
 public:
  void comeca(double fs_) { fs = fs_; n = 0; np = p = 0; rampa = 0; v = alvo = 0; k = 1; }
  void sobe(double pico_) { pico = pico_; rampa = 0.001 * fs; }
  void cai(double em, double de, double alvo_, double tau) { t[(size_t) np++] = {em * fs, de, alvo_, tau * fs}; }   // de < 0: continua de onde está
  double anda() {
    while (p < np && (double) n >= t[(size_t) p].em) { const auto& q = t[(size_t) p++]; if (q.de >= 0) v = q.de; alvo = q.alvo; k = std::exp(-1 / q.tau); v = alvo + (v - alvo) * std::exp(-((double) n - q.em) / q.tau); }
    const double y = (double) n < rampa ? pico * (double) n / rampa : v; if (p) v = alvo + (v - alvo) * k; n++; return y;
  }

 private:
  struct T { double em, de, alvo, tau; }; std::array<T, 4> t{}; double fs = 48000, v = 0, alvo = 0, k = 1, pico = 0, rampa = 0; int64_t n = 0; int np = 0, p = 0;
};

struct Voz {
  bool viva = false; int som = 0; uint64_t ordem = 0; int64_t n = 0, fim = 0; const Som* s = nullptr;
  std::array<double, 6> fase{}; std::array<int64_t, 3> para{}; std::array<nos::Onda::Ponto, 6> ponto{}; std::array<nos::Param, 2> hz{}; std::array<Env, 3> env{}; std::array<nos::Biquad, 3> f{}; nos::Satura2x sat;
  const nos::Curva* satura = nullptr; const nos::Curva* degrau = nullptr; double ganho = 0; bool clique = false; nos::Param corta{1};
};

class Motor {
 public:
  explicit Motor(double taxa = 48000);
  void prepara(double taxa);
  std::array<std::array<std::array<double, NC>, NS>, NM> val;                  // [máquina][som][controle]; vale a partir do próximo toque
  int maquina = 0; double swing = 0;                       // swing: fração do passo
  std::array<std::array<std::atomic<uint16_t>, NS>, NM> passos; std::array<std::atomic<uint16_t>, NM> ouve;   // um bit por passo; um bit por som que não está em mute
  void trocaMaquina(int m) { if (m != maquina) { maquina = m; aberto = nullptr; } }
  void toca(int som, double forca = 1);
  void notaOn(int nota, int vel) { const int s = somDaNota(maquina, nota); if (s >= 0) toca(s, vel / 100.0); }   // velocidade 100: o volume da página
  void notaOff(int) {}
  void panico();
  void relogio(bool toca, double passo, double porAmostra);                    // posição do Live em semicolcheias
  void processa(float* L, float* R, int n);
  int passo() const { return passoAtual; }
  bool soando(int som) const { return som < NS && aceso[(size_t) som] > 0; }

 private:
  void bate(int64_t passo); void rende(double* x, int n); void rendeVoz(Voz&, double* x, int n);
  double fs = 48000; nos::Onda quadrada, triangular; std::vector<float> ruido; std::array<Voz, VOZES> vozes; Voz* aberto = nullptr; uint64_t conta = 0;
  comum::Relogio par, impar; double swingUso = 0; int passoAtual = 0; std::array<int, NS> aceso{};
  nos::Compressor lim{-3, 0, 20, 0.002, 0.1}; nos::Atraso atraso;
};

}  // namespace bt
