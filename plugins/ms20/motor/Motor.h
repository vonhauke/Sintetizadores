// Motor de som do Monza 20: monofônico, VCO 1 + VCO 2 -> mixer -> passa-altas -> passa-baixas -> VCA, com painel de cabos.
// Tradução do bloco <script id="dsp"> de ms20/index.html; as letras (a), (b), (c) remetem a docs/pesquisa/ms20.md.
// Sem JUCE e sem alocação depois do construtor. As contas são em double, como no JavaScript, para dar o mesmo resultado.
#pragma once
#include <array>
#include <cstdint>

namespace ms20 {

constexpr int OS = 4;                    // osciladores e filtros rodam a 4x a taxa de amostragem
constexpr int NOTA_BASE = 36;            // (c) a tecla mais grave do teclado de 37 teclas

// jacks, na ordem de FONTES e DESTINOS da página
enum Fonte { mgTri, mgRect, eg1, eg1Rev, eg2Rev, kbdCv, kbdTrig, shOut, vcaOut, pink, white, roda, botao, espAmp, espBpf, espCv, espEnv, espTrig, phones, NF };
enum Destino { total, freq, extSig, hpCv, lpCv, initGain, trigIn, eg1Trig, vco12Cv, vco2Cv, shClock, shIn, vcaCtl, vcaIn, espIn, ND };
extern const char* const FONTES[NF];
extern const char* const DESTINOS[ND];

struct Parametros {                      // painel inicial (c), com os nomes da página
  int vco1Wave = 1, vco1Scale = 2, vco2Wave = 1, vco2Scale = 1, botao = 0;
  double pw = 0, pitch = 0, porta = 0, tune = 0, lvl1 = 7, lvl2 = 6, fmMg = 0, fmEg1 = 0;
  double hpCut = 0, hpPeak = 0, hpMg = 0, hpEg2 = 0, lpCut = 4.5, lpPeak = 5, lpMg = 0, lpEg2 = 4;
  double mgWave = 5, mgFreq = 5, eg1Delay = 0, eg1Attack = 0, eg1Release = 0;
  double eg2Hold = 0, eg2Attack = 0, eg2Decay = 6, eg2Sustain = 5, eg2Release = 5.5, volume = 7;
  double espLevel = 5, espLow = 0, espHigh = 10, espCv = 5, espThr = 5, roda = 0;
};

class Motor {
 public:
  explicit Motor(double taxa = 48000) { cabo.fill(-1); prepara(taxa); }
  void prepara(double taxa);             // zera tudo, menos os parâmetros e os cabos

  Parametros p;                          // depois de mudar algo aqui, chamar atualiza()
  void atualiza();
  std::array<int, ND> cabo;              // fonte ligada a cada destino, ou -1

  void notaOn(int n);
  void notaOff(int n);
  void panico();
  void processa(float* L, float* R, int n);

  bool ledMg() const { return V[mgTri] > 0; }
  bool ledPk() const { return pkLed > 0; }
  bool ledEt() const { return esp.trig; }

 private:
  struct Filtro { double s1 = 0, s2 = 0, v = 0, g = 0.01, M = 1, A = 1, k2 = 0, fc = 0; };
  struct MeiaBanda {                     // decimador 2:1 de meia banda (janela de Kaiser)
    explicit MeiaBanda(int meio);
    double par(double a, double b);
    int m, pos = 0; std::array<double, 30> h{}; double c = 0; std::array<double, 128> b{};
  };
  void teclas();
  double k35(Filtro& f, double ulp, double uhp);
  void corte(Filtro& f, double hz);

  double fs = 48000, fsOS = 192000;
  std::array<double, NF> V{};
  std::array<int, 128> conta{}; bool gate = false;
  double cv = 1, cvT = 1, ph1 = 0, ph2 = 0.37, mgPh = 0;
  double e1 = 0, t1 = 0, e2 = 0, t2 = 0; int f1 = 0, f2 = 0; bool tr1 = false, tr2 = false;
  double sh = 0; bool shCk = false; std::array<double, 3> pk{};
  Filtro hp, lp; MeiaBanda d1{11}, d2{29};
  int32_t sem = 22222, sem2 = 9731;
  struct { double hp = 0, lp = 0, env = 0; bool trig = false, arm = false; double cont = 0, cv = 0; } esp;
  int pkLed = 0;
  double aEnvA = 0, aEnvR = 0, g1 = 0, g2 = 0, duty = 0.5, mgInc = 0, mgR = 0.5, aA1 = 0, aR1 = 0, nD1 = 0, aA2 = 0, aD2 = 0, aR2 = 0, nH2 = 0, sus = 0;
  double aPorta = 0, gVol = 0, espG = 0, espAL = 0, espAH = 0, espAdj = 0, espThr = 0;
};

}  // namespace ms20
