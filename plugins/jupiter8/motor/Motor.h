// Motor de som do Monza 8: 8 vozes de dois osciladores, duas seções (Upper e Lower), modos de teclado e arpejador.
// Tradução do bloco <script id="dsp"> de jupiter8/index.html; as letras (a), (b), (c) remetem a docs/pesquisa/jupiter8.md.
#pragma once
#include <array>
#include <cstdint>

#include "Campos.h"

namespace jup {

// controles de uma seção, com os nomes e os padrões de PATCH0 na página
#define JUP_PATCH(X) X(lfoRate, 5) X(lfoDelay, 0) X(lfoWave, 0) X(fmLfo, 0) X(fmEnv, 0) X(fmDest, 1) X(pwm, 0) X(pwmSrc, 1) X(cross, 0) X(v1Range, 1) X(v1Wave, 1) \
  X(sync, 0) X(v2Low, 0) X(v2Range, 12) X(v2Fine, 0) X(v2Wave, 1) X(mix, 5) X(hpf, 0) X(cut, 7) X(res, 2) X(slope, 1) X(envMod, 0) X(envSrc, 1) X(vcfLfo, 0) X(key, 5) \
  X(level, 8) X(vcaLfo, 0) X(a1, 0) X(d1, 5) X(s1, 0) X(r1, 3) X(k1, 0) X(pol1, 0) X(a2, 0.3) X(d2, 5) X(s2, 8) X(r2, 3) X(k2, 0) \
  X(vco1Bend, 1) X(vco2Bend, 1) X(vcfBend, 0) X(vcoMod, 1) X(vcfMod, 0) X(bendVco, 5) X(bendVcf, 0) X(lfoVco, 0) X(lfoVcf, 0) X(rise, 0) X(port, 0) X(portMode, 1) X(assign, 0)
struct Patch { JUP_PATCH(CAMPO_DOUBLE) };
#define JUP_GLOBAL(X) X(keyMode, 0) X(split, 60) X(volume, 8) X(balance, 5) X(tune, 0) X(holdU, 0) X(holdL, 0) X(arpMode, 0) X(arpRange, 4) X(arpRate, 5) X(arpExt, 0) X(bend, 0) X(lfoBtn, 0)
struct Global { JUP_GLOBAL(CAMPO_DOUBLE) };
double Patch::*campoPatch(const char* nome);               // nullptr se não existir
double Global::*campoGlobal(const char* nome);

class Motor {
 public:
  explicit Motor(double taxa = 48000);
  void prepara(double taxa);
  std::array<Patch, 2> patch;                              // 0 Upper, 1 Lower; podem mudar a qualquer momento entre blocos
  const Global& global() const { return G; }
  void poe(double Global::*c, double v);                   // alguns globais soltam notas ao mudar
  void notaOn(int n, int = 0);
  void notaOff(int n);
  void soltaTudo();                                        // passa tudo ao release
  void soltaArpPreso();                                    // tira do arpejador as teclas que só o Hold segurava
  void panico();
  void afina();                                            // botão TUNE: zera a deriva entre as vozes
  void processa(float* L, float* R, int n);
  // ARPEGGIO em EXT: posição em passos no começo do bloco e avanço por amostra; avanço 0 = parado
  void relogio(double posicao, double avanco) { ext.pos = posicao; ext.inc = avanco; }

 private:
  struct Voz {
    int i = 0, sec = 0; double det = 0; int32_t sem = 0;
    bool act = false, kd = false, held = false; int n = 60, keyN = 60; int64_t t = 0;
    double e[2] = {0, 0}, ec[2] = {0, 0}; int f[2] = {0, 0}, ek[2] = {0, 0}, ef[2] = {0, 0};   // fase 0 parado, 1 ataque, 2 decaimento/sustentação, 3 release
    double p1 = 0, p2 = 0.3, hpS = 0, s[4] = {0, 0, 0, 0}, ts1 = 0, ts3 = 0, last2 = 0, lfoT = 0, port = 0, ug = 1; int cc = 0;
    struct { double f1, f2o, w, gF, kRes, comp, GH, g1, g2, xm, vcaK; } q{};
    void zera() { Voz v; v.i = i; v.sec = sec; v.det = det; v.sem = sem; *this = v; }
  };
  struct Lista {
    std::array<int, 128> v{}; int n = 0;
    void poe(int x) { if (n < (int) v.size()) v[(size_t) n++] = x; }
    int acha(int x) const { for (int i = 0; i < n; i++) if (v[(size_t) i] == x) return i; return -1; }
    void tira(int k) { for (n--; k < n; k++) v[(size_t) k] = v[(size_t) k + 1]; }
  };
  struct MeiaBanda { double h[30] = {}, c = 0, b[128] = {}; int pos = 0; MeiaBanda(); double par(double x, double y); };

  double rnd() { sem = (int32_t) ((uint32_t) sem * 1664525u + 1013904223u); return sem / 2147483648.0; }
  const Patch& patchDe(int sec) const { return G.keyMode == 0 ? patch[0] : patch[(size_t) sec]; }
  int poolDe(int sec) const { return G.keyMode == 0 || sec == 0 ? 0 : 4; }        // primeira voz da seção
  int poolN() const { return G.keyMode == 0 ? 8 : 4; }
  bool holdDe(const Voz& v) const { return G.keyMode == 1 ? (v.sec == 0 ? G.holdU : G.holdL) != 0 : G.holdU != 0 || G.holdL != 0; }
  void toca(int n); void solta(int n); void soltaVoz(Voz& v);
  void aloca(int sec, int n); void soloAtualiza(int sec); void uniAtribui(int sec);
  void gatilho(Voz& v, int n, int sec, bool retrig);
  void arpRetira(int n); void arpPara(); void arpPasso(); void arpSolta() { if (arp.tocando >= 0) { const int n = arp.tocando; arp.tocando = -1; solta(n); } }
  void envTick(Voz& v, int i, double a, double d, double s, double r, double kf);
  void calcula(Voz& v, const Patch& P, double lfo, double lv);

  Global G; double fs = 48000, fo = 96000;
  std::array<Voz, 8> vozes; struct { double ph, v, sh; } lfo[2]{};
  double rise = 0; int64_t idade = 0; int ultimo[2] = {-1, -1}; Lista solo[2], uni[2]; std::array<bool, 128> fisicas{}; int32_t sem = 98765;
  struct { Lista lista; int idx = 0, tocando = -1; double fase = 0; } arp;
  struct { double pos = 0, inc = 0, passo = -1; } ext;
  MeiaBanda dec; bool deriva = true;
};

}  // namespace jup
