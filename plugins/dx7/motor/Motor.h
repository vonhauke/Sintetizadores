// Motor de som do Monza 7: FM de 6 operadores, 32 algoritmos, 16 vozes, núcleo a 49 096 Hz.
// Tradução do bloco <script id="dsp"> de dx7/index.html; as letras (a), (b), (c) remetem a docs/pesquisa/dx7.md.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace dx {

// A voz é só números inteiros, na mesma ordem em que o painel e o plugin os trocam (plano.mjs).
struct Op { int r[4], l[4], bp, ld, rd, lc, rc, rs, ams, kvs, ol, modo, coarse, fine, det; };
struct Patch { Op op[6]; int pr[4], pl[4], alg, fb, sync, lfoV, lfoD, lfoPmd, lfoAmd, lfoSync, lfoW, pms, tr; };
constexpr int NP = 6 * 21 + 19;
static_assert(sizeof(Patch) == NP * sizeof(int));
Patch inicial();                                           // FM PIANO, a primeira voz da página

enum { wheel, foot, breath, toque, NC };                   // controladores
struct Destino { int range = 50, pitch = 0, amp = 0, bias = 0; };
struct Global {
  int tune = 0, mono = 0, bendRange = 2, bendStep = 0, portaModo = 0, gliss = 0, portaTime = 0;
  std::array<Destino, NC> ctl{{{50, 1, 0, 0}, {}, {}, {}}};
  double vol = 1, bend = 0; std::array<double, NC> cv{};
};

class Motor {
 public:
  explicit Motor(double taxa = 48000);
  void prepara(double taxa);
  Patch p = inicial(); Global g;                           // podem mudar a qualquer momento entre blocos
  void notaOn(int n, int vel = 100);
  void notaOff(int n);
  void pedal(bool v);
  void soltaTudo();
  void panico();
  void processa(float* L, float* R, int n);

 private:
  struct Eg { double lvl = 0, tgt = 0, inc = 0; int ix = 0; bool sobe = false, feito = false; };
  struct Voz {
    bool ativa = false, baixo = false, sus = false; int nota = 60, vel = 100; int64_t sid = 0; double gl = 0;
    std::array<Eg, 6> eg; int ph[6] = {}, inc[6] = {}, y1[6] = {}, y2[6] = {}, out[6] = {}, kls[6] = {}, vAtt[6] = {}, rsAdd[6] = {}, att[6] = {}, lv[6] = {};
    double pl = 0, pinc = 0, palvo = 0; int pix = 0; bool pfeito = true, psobe = false;
  };
  struct Bq { double b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; void faz(double fc, double fs); double passa(double x) { const double o = b0 * x + z1; z1 = b1 * x - a1 * o + z2; z2 = b2 * x - a2 * o; return o; } };
  double rand();
  void inicia(Voz& v, int n, int vel, int de, bool legato);
  void tiraPressa(int n);
  void larga(Voz& v) { v.baixo = false; if (sust) v.sus = true; else solta(v); }
  void solta(Voz& v);
  double alvo(const Voz& v, int o, int ix) const;
  void avanca(Voz& v, int o, int ix); void chegou(Voz& v, int o); void stepEnv(Voz& v);
  void pAvanca(Voz& v, int ix); void pChegou(Voz& v); void pStep(Voz& v);
  double lfoOnda() const;
  void blocoGlobal(); void blocoVoz(Voz& v);
  double nucleo();

  double fs = 48000, razao = 1, rf = 0, volS = 1; std::array<Voz, 16> vozes; std::array<double, 4> y{};
  int64_t cont = 0; bool sust = false; std::array<int, 128> pressas{}; int np = 0, ultima = -1;
  double lfoP = 0, lfoSH = 0.5, lfoT = 0, atraso = 0, fadeIn = 0, dp = 0, da = 0, bias = -1, bendOit = 0; int sh = 17; uint32_t semente = 12345;
  Bq f1, f2; bool usaF1 = true, usaF2 = true; int sub = 0;
};

}  // namespace dx
