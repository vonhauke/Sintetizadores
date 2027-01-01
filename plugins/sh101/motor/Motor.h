// Motor de som do Monza 101, a partir do grafo de 101/index.html. Sem sequenciador; o arpejador segue o andamento do Live.
#pragma once
#include <array>
#include "Campos.h"
#include "Nos.h"
#include "Relogio.h"

namespace sh {

// contínuos de 0 a 1, como na página; chaves na ordem de SW_OPTS
#define SH_CAMPOS(X) X(lfoRate, .45) X(vcoMod, 0) X(pw, .5) X(pulse, 0) X(saw, .8) X(sub, .5) X(noise, 0) X(vcfFreq, .45) X(vcfRes, .35) X(vcfEnv, .5) X(vcfMod, 0) X(vcfKybd, .5) \
  X(A, .05) X(D, .45) X(S, .4) X(R, .3) X(volume, .7) X(tune, .5) X(porta, .25) X(bendVco, .3) X(bendVcf, .3) \
  X(lfoWave, 0) X(range, 1) X(pwmSrc, 1) X(subMode, 0) X(vcaMode, 0) X(trig, 0) X(portaSw, 1) X(transpose, 1) X(arp, 0) X(bend, 0)
struct Parametros { SH_CAMPOS(CAMPO_DOUBLE) };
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
  void bender(double v) { eBend.vai(v, .01, fs); }
  void panico();
  void relogio(bool roda, double passo, double porAmostra) { rel.poe(roda, passo, porAmostra); passoInc = porAmostra; }   // em semicolcheias
  bool soando(int n) const { return fis[(size_t) n] >= 0 || (arpLigado() && noArp[(size_t) n]); }
  void processa(float* L, float* R, int n);

 private:
  bool arpLigado() const { return p.arp > .5; }
  double transposicao() const { return p.transpose < .5 ? 12 : p.transpose < 1.5 ? 0 : -12; }
  double hzLfo() const { return 0.1 * std::pow(2, p.lfoRate * 8.2); }
  void afina(int nota, bool desliza);
  void envOn(); void envOff(); void solta(bool teclado);
  void toca(int nota, bool legato, bool teclado);
  void passoDoArp(); void tudoOff(); void arpDasTeclas(); void largura();
  double fs = 48000; nos::Onda serra, quad, p25, tri; double fSaw = 0, fSub = 0, fLfo = 0; nos::Ruido ruido, ruidoLfo{777}, sorte{4242};
  nos::Param hzSaw{440}, hzSub{440}, det, nSaw, nPulse, nSub, nNoise, pwMan, pwLfo, pwEnv, env, gate, gEnv{1}, gGate, hzL{440}, sOsc{1}, sRand, sNoise, lPitch, lCut, eCut, track, eBend, bVco, bVcf;
  nos::Curva limiar{[](double x) { return std::tanh(40 * x); }}; nos::Satura4x pulso; nos::Cadeia cad{1.8, 25}; double rand = 0, randFase = 1;
  Parametros ant; int atual = -1; bool portao = false, segura = false, disparoLfo = false; double lfoFase = 0; bool lfoSoltou = true;
  std::array<int, 128> fis{}, pilha{}; std::array<bool, 128> noArp{}; int nFis = 0, np = 0, conta = 0;
  comum::Relogio rel; double passoInc = 0, livre = 1, resta = -1;
};

}  // namespace sh
