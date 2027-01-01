// Motor de som do Monza 2600: semimodular monofônico. O grafo de ligações é livre (cabos), então tudo roda amostra a amostra,
// a 2x a taxa, em volts. Os módulos são calculados numa ordem fixa; quem lê uma saída calculada depois lê o valor da amostra anterior.
// Tradução do bloco <script id="dsp"> de arp2600/index.html; as letras (a), (b), (c) remetem a docs/pesquisa/arp2600.md.
#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "Campos.h"

namespace arp {

constexpr int OS = 2;
// saídas (fontes de sinal); as três primeiras e mix não têm jack
#define ARP_SAIDAS(X) X(zero) X(p10) X(m10) X(mix) X(pre) X(ef) X(rm) X(v1saw) X(v1sq) X(v2tri) X(v2saw) X(v2sin) X(v2pul) X(v3saw) X(v3pul) \
  X(vcf) X(adsr) X(ar) X(gate) X(trig) X(vca) X(mixA) X(mixB) X(outL) X(outR) X(rev) X(noise) X(inv1) X(inv2) X(lag) X(clk) X(sh) X(kbd) X(swA) X(swB) X(swC) X(mult)
// entradas e o sinal pré-ligado em cada uma: (a) rótulos do painel, (b) manual da reedição
#define ARP_ENTRADAS(X) X(preIn, zero) X(efIn, pre) X(rmA, v1saw) X(rmB, v2sin) X(v1k, kbd) X(v1b, sh) X(v1c, adsr) X(v1d, v2sin) \
  X(v2k, kbd) X(v2b, sh) X(v2c, adsr) X(v2d, v1sq) X(v2pwm, noise) X(v3k, kbd) X(v3b, noise) X(v3c, adsr) X(v3d, v2sin) \
  X(fa1, rm) X(fa2, v1sq) X(fa3, v2pul) X(fa4, v3saw) X(fa5, noise) X(fk, kbd) X(fc2, adsr) X(fc3, v2sin) X(shGate, clk) X(va1, vcf) X(va2, rm) X(vlin, ar) X(vexp, adsr) \
  X(mx1, vcf) X(mx2, vca) X(panIn, mix) X(inL, zero) X(inR, zero) X(revIn, mix) X(vp1, zero) X(vp2, m10) X(vp3, zero) X(vp4, kbd) X(vp5, zero) X(vp6, p10) X(lagIn, ef) \
  X(shIn, noise) X(extClk, zero) X(swA_i, zero) X(swB_i, zero) X(swC_i, zero) X(mult1_i, zero) X(mult2_i, zero) X(mult3_i, zero) X(mult4_i, zero)
#define ARP_S(n) n,
#define ARP_E(n, s) n,
namespace S { enum { ARP_SAIDAS(ARP_S) N }; }
namespace E { enum { ARP_ENTRADAS(ARP_E) N }; }
#undef ARP_S
#undef ARP_E
int saida(const char* jack);             // índice do jack usado como saída (mult1 a mult4 são a mesma) ou -1
int entrada(const char* jack);           // índice do jack usado como entrada ou -1

#define ARP_PARAMS(X) X(preGain, 0) X(preRange, 0) X(ef, 0) X(rmA, 0) X(rmB, 0) X(rmDC, 0) \
  X(f1, 0.27187) X(fine1, 0) X(lf1, 0) X(v1b, 0) X(v1c, 0) X(v1d, 0) X(f2, 0.27187) X(fine2, 0.01) X(lf2, 0) X(pw2, 50) X(v2b, 0) X(v2c, 0) X(v2d, 0) X(pwm2, 0) \
  X(f3, 0.17153) X(fine3, 0) X(lf3, 0) X(pw3, 50) X(v3b, 0) X(v3c, 0) X(v3d, 0) X(ff, 0.45) X(ffine, 0) X(res, 0.2) X(fa1, 0) X(fa2, 0.7) X(fa3, 0.7) X(fa4, 0) X(fa5, 0) X(fc2, 0.45) X(fc3, 0) \
  X(atk, 0.05) X(dec, 0.6) X(sus, 0.5) X(rel, 0.55) X(arA, 0.05) X(arR, 0.5) X(gateSw, 0) X(gain0, 0) X(va1, 1) X(va2, 0) X(vlin, 1) X(vexp, 0) \
  X(m1, 0) X(m2, 0.75) X(pan, 0) X(revL, 0.25) X(revR, 0.25) X(nCor, 1) X(nNiv, 0.5) X(vp2, 0) X(vp4, 0) X(vp6, 0) X(lag, 0) X(shLvl, 0.5) X(shRate, 0.5) \
  X(tune, 0) X(interval, 1) X(porta, 0) X(deriva, 1)
struct Parametros { ARP_PARAMS(CAMPO_DOUBLE) };
double Parametros::*campo(const char* nome);

class Motor {
 public:
  explicit Motor(double taxa = 48000) { cabo.fill(-1); prepara(taxa); }
  void prepara(double taxa);             // aloca e zera tudo, menos os parâmetros e os cabos

  Parametros p;                          // depois de mudar algo aqui, chamar atualiza()
  void atualiza();
  std::array<int, E::N> cabo;            // saída ligada a cada entrada, ou -1; depois de mudar, chamar religa()
  void religa();

  void notaOn(int n, int = 0);
  void notaOff(int n);
  void panico();
  void manual(bool v) { manualOn = v; }
  void processa(float* L, float* R, int n);

 private:
  struct Atraso { std::vector<float> b; size_t i = 0; };
  struct Linha { std::vector<float> b; size_t i = 0; double lp = 0, g = 0; std::array<Atraso, 3> ap; };
  double mola(double x);                 // reverb de mola, aproximado (c): duas linhas de atraso com dispersão por passa-tudo
  bool alvoTecla();
  void teclas();
  void sorteiaDeriva();
  void bloco(float* L, float* R, int n);

  double fs = 48000, fo = 96000;
  std::array<double, S::N> o{}; std::array<int, E::N> I{}; bool revLigado = false;
  std::array<double, 3> ph{}, der{}, base{}, afin{};
  int32_t seed = 0x1234567;
  std::array<double, 7> pk{}; double red = 0, ckPh = 0; bool ckAnt = false;
  std::array<bool, 128> presa{}; int presas = 0;
  double kv = 0, kAlvo = 0, gateK = 0; int trigN = 0; bool manualOn = false;
  double adsr = 0, ar = 0; int fase = 0;
  double efA = 0, efB = 0, lagV = 0, rmHa = 0, rmHb = 0, fhp = 0, gAntF = -1, cvAntF = 0, G = 0; bool semCorte = true;
  std::array<double, 4> s{};
  std::array<Linha, 2> linhas; double mHp = 0, mLp = 0, mKHp = 0, mKLp = 0, mKDamp = 0;
  std::array<double, 47> h{}; std::array<double, 64> bL{}, bR{}; int bi = 0; double dcL = 0, dcR = 0;
  int falta = 0;                         // amostras até o próximo sorteio da deriva
  double fBase = 0, k = 0, kA = 0, kD = 0, kR = 0, kArA = 0, kArR = 0, kLag = 0, kEf = 0, kPorta = 1, dCk = 0, gPre = 0, kHa = 0, kHb = 0, kHf = 0, kRed = 0;
};

}  // namespace arp
