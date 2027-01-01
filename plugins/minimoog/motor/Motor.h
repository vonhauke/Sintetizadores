// Motor de som do Monza D, a partir do grafo de minimoog/index.html. Sem sequenciador.
#pragma once
#include <array>
#include "Campos.h"
#include "Nos.h"

namespace mm {

// contínuos de 0 a 1, como na página; r e w de 0 a 5; chaves 0 ou 1 (modA: Osc 3, envelope; modB: ruído, LFO; noise: branco, rosa)
#define MM_CAMPOS(X) X(tune, .5) X(glide, .3) X(modMix, .5) X(lfoRate, .35) X(modWheel, 0) X(r1, 3) X(w1, 2) X(r2, 3) X(f2, .51) X(w2, 2) X(r3, 2) X(f3, .5) X(w3, 3) X(v1, .7) X(v2, .7) X(v3, .5) X(vn, 0) \
  X(cutoff, .55) X(emph, .25) X(contour, .5) X(fA, 0) X(fD, .5) X(fS, .3) X(lA, 0) X(lD, .6) X(lS, .7) X(volume, .6) \
  X(osc3k, 1) X(oscMod, 0) X(filtMod, 0) X(kb1, 1) X(kb2, 1) X(on1, 1) X(on2, 1) X(on3, 1) X(onN, 0) X(mainOut, 1) X(a440, 0) X(power, 1) X(glideOn, 0) X(decayOn, 1) X(modA, 0) X(modB, 1) X(noise, 0) X(bend, 0)
struct Parametros { MM_CAMPOS(CAMPO_DOUBLE) };
double Parametros::*campo(const char* nome);

class Motor {
 public:
  explicit Motor(double taxa = 48000) { prepara(taxa); }
  using Ajustes = Parametros; Parametros p;
  void prepara(double taxa);
  void aplica();                                           // depois de mudar p
  void notaOn(int n, int = 100);
  void notaOff(int n);
  void hold(bool v);
  void panico();
  bool soando(int n) const { return tecla[(size_t) n]; }
  void processa(float* L, float* R, int n);

 private:
  void afina(int nota, bool desliza);
  void envOn(); void envOff();
  double fs = 48000; std::array<nos::Onda, 6> ondas; nos::Onda tri, seno; double f1 = 0, f2 = 0, f3 = 0, fl = 0, fa = 0; nos::Ruido ruido; double r0 = 0, r1 = 0, r2 = 0, r3 = 0, r4 = 0, r5 = 0, r6 = 0;
  std::array<nos::Param, 3> hz, det, niv; nos::Param nivN, hzL{440}, sBr{1}, sRo, aOsc, aEnv, bRui, bLfo, mA{.5}, mB{.5}, roda, dOsc, dFil, eCut, track, eBend, eF, eV, saida{1}, mestre{1}, tom;
  nos::Curva entrada{[](double x) { return std::tanh(1.5 * x) / std::tanh(1.5); }}; nos::Satura2x sat; nos::Cadeia cad{1.6, 22};
  Parametros ant; int atual = -1; std::array<bool, 128> tecla{}; std::array<int, 128> pilha{}; int np = 0; bool segura = false, presa = false;
};

}  // namespace mm
