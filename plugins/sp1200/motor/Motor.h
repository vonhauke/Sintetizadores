// Motor de som do Monza 1200: memória de 12 bits a 26,04 kHz lida sem interpolação, 8 canais com filtros próprios.
// Tradução do bloco <script id="dsp"> de sp1200/index.html; as letras (a), (b), (c) remetem a docs/pesquisa/sp1200.md.
// A diferença é o relógio: em vez do Run/Stop da página, os pulsos vêm do Live.
#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <vector>
#include "Relogio.h"

namespace sp {

constexpr int NS = 32, ZONA = 65100;                       // sons; (a) 2,5 s por banco
struct Par { int nivel = 24, val = 16, modo = 0, canal = 0; };                       // modo: 0 TUNED, 1 DECAYED
struct Banco { std::array<std::shared_ptr<const std::vector<int16_t>>, NS> som; };   // as amostras
struct Ev { int t, som, vel, tune; };                      // t em pulsos (24 por semínima); tune -1 = o do som
struct Seg { int total = 192, swing = 12, tpc = 96; std::vector<Ev> evs; std::vector<int> quando; };   // evs na ordem em que tocam; quando = pulso já com swing
struct Programa {                                          // o que o painel guarda além dos controles
  std::array<std::array<int, 2>, NS> corte{};              // início e fim de cada som; fim 0 = inteiro
  std::vector<Seg> segs; std::vector<int> ordem; bool song = false;
};
Seg fazSeg(int compassos, int num, int den, int swing, std::vector<Ev> evs);

class Motor {
 public:
  explicit Motor(double taxa = 48000);
  void prepara(double taxa);
  std::array<Par, NS> par;
  double mixVol = 0.8, metVol = 0.5; int ac = 6, metro = 24, aloc = 0, solo = -1, cru = 0; bool rec = false;

  void poeBanco(const Banco* b);                           // cala os sons cuja amostra mudou
  void poePrograma(const Programa* p) { prog = p; }
  void toca(int som, int vel = 31, int tune = -1, bool grava = false);
  void repete(int som, int vel, int tune, bool on);        // TAP/REPEAT seguro
  void apaga(int som, bool on);                            // ERASE seguro, gravando
  void soltaPads() { nr = na = 0; }
  void cala() { for (auto& c : can) c.som = -1; }
  bool soando(int som) const { for (auto& c : can) if (c.som == som) return true; return false; }
  void relogio(bool roda, double pulso, double porAmostra) { rel24.poe(roda, pulso, porAmostra); pulsoLivre = porAmostra; }
  void processa(float* L, float* R, int n);
  // para o painel
  int parte() const { return onde; }
  int pulso() const { return tick; }
  struct Saida { int apaga, t, som, vel, tune; };          // notas gravadas ou apagadas, para o painel pôr no segmento
  std::array<Saida, 64> saida{}; int ns = 0;

 private:
  struct Canal {
    int som = -1, tipo = 0; double pos = 0, inc = 1, niv = 0, env = 255, dEnv = 0, ant = 0, novo = 0, fe = 0, g = 0; int fim = 0; const int16_t* d = nullptr;
    std::array<double, 4> s{}; const double* bq = nullptr;
  };
  struct Rep { int som, vel, tune; };
  struct Pula { int som, tune, t; int64_t em; };
  bool acha(int64_t t, int& p, int& r) const;              // em que segmento e pulso a posição do Live cai
  void grava(int som, int vel, int tune, double tp);
  void avanca(int64_t t);
  void clique(bool forte) { cf = forte ? 1760 : 1175; ca = forte ? 1 : 0.6; cph = 0; }

  double fs = 48000, fso = 96000, kFe = 0, passo = 0, rel = 0; std::array<Canal, 8> can; double bqA[5] = {}, bqB[5] = {};
  std::array<float, 95> h{}; std::array<float, 128> buf{}; int bp = 0;
  const Banco* banco = nullptr; const Programa* prog = nullptr;
  comum::Relogio rel24; int onde = 0, tick = 0; double livre = 0, pulsoLivre = 0; int64_t nLivre = 0;
  std::array<Rep, 16> reps{}; int nr = 0; std::array<int, 16> apg{}; int na = 0; std::array<Pula, 16> pula{}; int np = 0;
  double cf = 0, cph = 0, ca = 0;
};

}  // namespace sp
