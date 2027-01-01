// Motor de som do Monza CZ: distorção de fase, 8 vozes, núcleo inteiro a 40 kHz.
// Tradução do bloco <script id="dsp"> de cz101/index.html; as letras (a), (b), (c) remetem a docs/pesquisa/cz101.md.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace cz {

constexpr int NV = 8;
// O timbre é só números inteiros, na mesma ordem em que o painel e o plugin os trocam (plano() em gera-painel.mjs).
struct Envelope { int r[8], l[8], sus, fim; };             // sus: 0 sem sustain, 1 a 8 o passo; fim: 1 a 8
struct Linha { int w0, w1, kfW, kfA; Envelope dco, dcw, dca; };
struct Tom { int lineSel, oct, detS, detO, detN, detF, vibW, vibD, vibR, vibP, ring, noise; Linha l[2]; };   // detS: 0 negativo, 1 positivo
constexpr int NT = 12 + 2 * (4 + 3 * 18);
static_assert(sizeof(Tom) == NT * sizeof(int));
Tom inicial();                                             // (a) INITIALIZE

struct Parametros { double vol = 0.9, bend = 0; int solo = 0, mix = 0, mixLevel = 9, portOn = 0, portTime = 0, vibOn = 1, bendRange = 2, master = 0, transp = 0; };

class Motor {
 public:
  explicit Motor(double taxa = 48000);
  void prepara(double taxa);
  Parametros p; Tom tom = inicial(), tom2 = inicial();     // valem a partir da próxima nota
  void notaOn(int n, int = 0);
  void notaOff(int n);
  void pedal(bool v);
  void panico();
  void processa(float* L, float* R, int n);

 private:
  enum Tipo { DCO, DCW, DCA };
  struct Env {
    Tipo tipo = DCO; Envelope def{}; int cur = 0, tgt = 0, rate = 8, i = 0, add = 0; bool dir = false, done = true, wait = false, rel = false;
    void inicia(const Envelope& d, int soma);
    void passo(); void avanca(); void solta(); void tick();
  };
  struct Voz {
    bool act = false; Env dco, dcw, dca; uint32_t pos = 0, step = 0; int lim = 1024, pm = 0, pctl = 0, pLast = -1, last = 0, w0 = 0, w1 = 0, win = 0, oct = 0, par = -1;
    double gain = 1, kfw = 1, det = 0; bool ring = false, noiz = false;
  };
  struct Nota { int n = 0; std::array<int, 4> voz{}; int nv = 0; bool held = false, pend = false; double lfoT = 0, lfoPh = 0, vib = 0, port = 0, portRate = 0; int vibW = 1, vibD = 0, vibR = 0, vibP = 0; };
  uint32_t rnd() { sem = sem * 1664525u + 1013904223u; return sem >> 8; }
  void mata(int k);
  void desliza(Nota& i, int n);
  void solta(Nota& i);
  void pitchCtl(Nota& i);
  double nucleo();
  int livres() const;

  std::vector<double> tabela;                              // (b) passo da fase por valor de pitch (1/512 de semitom)
  std::array<Voz, NV> vozes; std::array<Nota, NV> notas; int nn = 0;   // notas em ordem de idade
  std::array<int, 256> pilha{}; int np = 0;                // teclas seguradas no SOLO e no TONE MIX
  uint32_t cnt = 0, sem = 20211115; double rf = 0, razao = 1; std::array<double, 4> y{};
  double b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; bool sust = false;
};

}  // namespace cz
