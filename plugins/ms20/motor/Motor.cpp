#include "Motor.h"

#include <algorithm>
#include <cmath>

namespace ms20 {

const char* const FONTES[NF] = {"mgTri", "mgRect", "eg1", "eg1Rev", "eg2Rev", "kbdCv", "kbdTrig", "shOut", "vcaOut", "pink", "white", "roda", "botao",
  "espAmp", "espBpf", "espCv", "espEnv", "espTrig", "phones"};
const char* const DESTINOS[ND] = {"total", "freq", "extSig", "hpCv", "lpCv", "initGain", "trigIn", "eg1Trig", "vco12Cv", "vco2Cv", "shClock", "shIn", "vcaCtl", "vcaIn", "espIn"};

namespace {
constexpr double PI = 3.14159265358979323846;
const double F_REF = 65.406;             // (c) Hz por volt em 8' (Hz/V) (a)
const double K1 = 58.4, R_G = 4700, R_F = 270e3;   // (b) estágio de ganho do filtro: 1 + 270k/4,7k
const double D_IS = 2.5e-9, D_NVT = 0.045;         // (c) diodos do limitador (valores típicos de 1N4148)
const double K1_EF = 1 + 1 / (1 / R_F + 2 * D_IS / D_NVT) / R_G;   // ganho de pequeno sinal do estágio, com a condutância dos diodos
const double K_MAX = 2.6;                // (c) ganho de laço com PEAK em 10; oscila a partir de 7/3 (b)
const double U_VCO = 0.015;              // (c) volts na entrada do filtro para um VCO com o nível em 10
const double G_SAIDA = 4.0;              // (c) da saída do filtro para a escala digital
const double DESAFINA2 = 2;              // (c) cents de desvio fixo do VCO 2

double corteHz(double k) { return 50 * std::pow(300, k / 10); }                       // (a) 50 Hz a 15 kHz; a lei exponencial é (c)
double tempoEg(double k) { return 0.001 * std::pow(10, 0.4 * k); }                    // (c) 1 ms a 10 s (o máximo é (a))
double tempoHold(double k) { return k <= 0 ? 0 : 0.002 * std::pow(10, 0.4 * k); }     // (c) até 20 s (a)
double tempoDelay(double k) { return k <= 0 ? 0 : tempoEg(k); }
double tempoPorta(double k) { return k <= 0 ? 0 : 0.01 * std::pow(10, 0.3 * k); }     // (c) até 10 s (a)
double mgHz(double k) { return 0.1 * std::pow(200, k / 10); }                         // (a) 0,1 a 20 Hz
double espLowHz(double k) { return 50 * std::pow(50, k / 10); }
double espHighHz(double k) { return 100 * std::pow(50, k / 10); }                     // (a) faixas

// limitador do estágio de ganho: saída em função da tensão de entrada (0 a 0,5 V); acima disso vale a fórmula do diodo sozinho
constexpr int TD_N = 8192; constexpr double TD_X = 0.5, TD_ESC = TD_N / TD_X;
struct TabelaDiodo {
  std::array<double, TD_N + 2> t;
  TabelaDiodo() {
    for (int j = 0; j < TD_N + 2; j++) {
      const double v = j / TD_ESC, i = v / R_G; double vf = std::min(i * R_F, D_NVT * std::asinh(i / (2 * D_IS)));
      for (int k = 0; k < 40; k++) { const double e = vf / D_NVT; vf -= (vf / R_F + 2 * D_IS * std::sinh(e) - i) / (1 / R_F + 2 * D_IS / D_NVT * std::cosh(e)); }
      t[(size_t) j] = v + vf;
    }
  }
};
const TabelaDiodo TD;

double blep(double t) {                  // resíduo de um degrau de -1 para +1 limitado em banda, t em amostras, de -2 a 2
  if (t < -1) { const double a = t + 2; return a * a * a * a / 12; }
  if (t < 0) return 1 + (4 * t - 2 * t * t * t - 0.75 * t * t * t * t) / 3;
  if (t < 1) return -1 + (4 * t - 2 * t * t * t + 0.75 * t * t * t * t) / 3;
  const double a = 2 - t; return -a * a * a * a / 12;
}
double bl(double ph, double inc) { return ph < 2 * inc ? blep(ph / inc) : ph > 1 - 2 * inc ? blep((ph - 1) / inc) : 0; }
double ruido(int32_t& s) { s = (int32_t) ((uint32_t) s * 1664525u + 1013904223u); return s / 2147483648.0; }
}  // namespace

Motor::MeiaBanda::MeiaBanda(int meio) : m(meio) {   // meio ímpar: 2*meio+1 coeficientes
  const auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
  double soma = 0.5;
  for (int k = 1; k <= meio; k += 2) { h[(size_t) k] = std::sin(PI * k / 2) / (PI * k) * i0(8 * std::sqrt(1 - (k / (meio + 0.5)) * (k / (meio + 0.5)))) / i0(8); soma += 2 * h[(size_t) k]; }
  for (int k = 1; k <= meio; k += 2) h[(size_t) k] /= soma;
  c = 0.5 / soma;
}
double Motor::MeiaBanda::par(double x0, double x1) {
  b[(size_t) pos] = x0; b[(size_t) ((pos + 1) & 127)] = x1; pos = (pos + 2) & 127;
  const int q0 = pos - 1 - m; double y = c * b[(size_t) (q0 & 127)];
  for (int q = 1; q <= m; q += 2) y += h[(size_t) q] * (b[(size_t) ((q0 - q) & 127)] + b[(size_t) ((q0 + q) & 127)]);
  return y;
}

void Motor::prepara(double taxa) {
  fs = taxa; fsOS = fs * OS;
  V.fill(0); conta.fill(0); gate = false;
  cv = cvT = 1;                          // (c) repouso inicial do teclado: tecla mais grave (1 V)
  ph1 = 0; ph2 = 0.37; mgPh = 0; e1 = t1 = e2 = t2 = 0; f1 = f2 = 0; tr1 = tr2 = false; sh = 0; shCk = false; pk.fill(0);
  hp = {}; lp = {}; d1.b.fill(0); d2.b.fill(0); d1.pos = d2.pos = 0; sem = 22222; sem2 = 9731; esp = {}; pkLed = 0;
  aEnvA = 1 - std::exp(-1 / (0.003 * fs)); aEnvR = 1 - std::exp(-1 / (0.06 * fs));
  atualiza();
}

void Motor::atualiza() {
  const auto a = [this](double t) { return t <= 0 ? 1 : 1 - std::exp(-1 / (t * fs)); };
  g1 = (p.lvl1 / 10) * (p.lvl1 / 10); g2 = (p.lvl2 / 10) * (p.lvl2 / 10);             // (c) potenciômetro de áudio
  hp.k2 = K_MAX * p.hpPeak / 10 / K1_EF; lp.k2 = K_MAX * p.lpPeak / 10 / K1_EF;       // (b) realimentação; oscila com ganho de laço 7/3
  duty = 0.5 * (1 - p.pw / 10);                                                        // (a) de 1:1 até o pulso sumir
  mgInc = mgHz(p.mgFreq) / fs; mgR = std::max(0.02, std::min(0.98, p.mgWave / 10));
  aA1 = a(tempoEg(p.eg1Attack) / 1.466); aR1 = a(tempoEg(p.eg1Release) / 4.6); nD1 = tempoDelay(p.eg1Delay) * fs;
  aA2 = a(tempoEg(p.eg2Attack) / 1.466); aD2 = a(tempoEg(p.eg2Decay) / 4.6); aR2 = a(tempoEg(p.eg2Release) / 4.6);
  nH2 = tempoHold(p.eg2Hold) * fs; sus = p.eg2Sustain / 10;
  aPorta = a(tempoPorta(p.porta) / 4.6);
  gVol = (p.volume / 10) * (p.volume / 10);                                            // (c)
  espG = (p.espLevel / 10) * (p.espLevel / 10) * 10;                                   // (c)
  espAL = 1 - std::exp(-2 * PI * espLowHz(p.espLow) / fs); espAH = 1 - std::exp(-2 * PI * std::min(0.45 * fs, espHighHz(p.espHigh)) / fs);
  espAdj = std::pow(2, (p.espCv - 5) / 2.5); espThr = 0.05 + p.espThr / 10 * 4.9;      // (c)
}

// teclado: monofônico, prioridade para a nota mais aguda, um só disparo (b)
void Motor::notaOn(int n) { if (n < 0 || n > 127) return; conta[(size_t) n]++; teclas(); }
void Motor::notaOff(int n) { if (n < 0 || n > 127 || !conta[(size_t) n]) return; conta[(size_t) n]--; teclas(); }
void Motor::panico() { conta.fill(0); gate = false; }
void Motor::teclas() {
  int alta = 127; while (alta >= 0 && conta[(size_t) alta] <= 0) alta--;
  gate = alta >= 0;
  if (gate) cvT = std::pow(2, (alta - NOTA_BASE) / 12.0);                              // (a) tensão exponencial: dobra a cada oitava
}

// Um filtro Korg35: Sallen-Key com R1 = R2/3 e C1 = 3·C2 (b), limitador de diodos no caminho direto (b).
// Estados nos dois capacitores; integração por trapézio; a realimentação é resolvida no mesmo instante (Newton).
// ulp entra como passa-baixas; uhp entra no capacitor que iria ao terra e dá o passa-altas de 6 dB/oitava.
double Motor::k35(Filtro& f, double ulp, double uhp) {
  const double g = f.g, M = f.M, B = g * M, A = f.A, k2 = f.k2, C = f.s2 + uhp + B * (f.s1 + g * ulp);
  double v = f.v, y = 0, dy = 0;
  for (int it = 0; it < 4; it++) {
    const double a = v < 0 ? -v : v;
    if (a < TD_X) { const double x = a * TD_ESC; const int j = (int) x; const double t0 = TD.t[(size_t) j]; dy = TD.t[(size_t) j + 1] - t0; y = t0 + dy * (x - j); dy *= TD_ESC; }
    else { const double i = a / R_G, r = std::sqrt(i * i + 4 * D_IS * D_IS); y = a + D_NVT * std::log((i + r) / (2 * D_IS)); dy = 1 + D_NVT / (R_G * r); }
    if (v < 0) y = -y;
    if (it == 3) break;
    v -= (A * v - B * k2 * y - C) / (A - B * k2 * dy);
  }
  const double F = k2 * y, v1 = M * (f.s1 + g * ulp + g * v / 3 + F);
  f.s1 = 2 * (v1 - F) - f.s1; f.s2 = 2 * (v - uhp) - f.s2 + 1e-24; f.v = v;
  return y;
}
void Motor::corte(Filtro& f, double hz) {
  hz = hz < 5 ? 5 : hz > 22000 ? 22000 : hz;
  if (hz == f.fc) return;
  f.fc = hz; const double g = std::tan(PI * hz / fsOS); f.g = g; f.M = 1 / (1 + 4 * g / 3); f.A = 1 + g - g * g * f.M / 3;
}

void Motor::processa(float* L, float* R, int n) {
  const int w1 = p.vco1Wave, w2 = p.vco2Wave;
  const auto tem = [this](Destino d) { return cabo[d] >= 0; };
  const auto em = [this](Destino d) { return V[(size_t) cabo[d]]; };
  const double hpHz = corteHz(p.hpCut), lpHz = corteHz(p.lpCut);
  for (int i = 0; i < n; i++) {
    // gerador de modulação (a): de serra descendente a triângulo a serra ascendente; a outra saída é o retângulo correspondente
    mgPh += mgInc; if (mgPh >= 1) mgPh -= 1;
    const double r = mgR, tri = mgPh < r ? -1 + 2 * mgPh / r : 1 - 2 * (mgPh - r) / (1 - r);
    V[mgTri] = 2.5 * tri; V[mgRect] = mgPh < r ? 0 : 5;
    // gatilhos: S-trig, ativo com a linha no terra (a); aqui, abaixo de 2,5 V (c)
    V[kbdTrig] = gate ? 0 : 5;
    const bool trig = tem(trigIn) ? em(trigIn) < 2.5 : gate, trig1 = tem(eg1Trig) ? em(eg1Trig) < 2.5 : trig;
    // EG1 (0 parado, 1 espera, 2 ataque, 3 cheio, 4 release) (b)
    if (trig1 != tr1) { tr1 = trig1; if (trig1) { if (nD1 > 0) { f1 = 1; t1 = nD1; } else f1 = 2; } else f1 = e1 > 0 ? 4 : 0; }
    if (f1 == 1) { if (--t1 <= 0) f1 = 2; }
    else if (f1 == 2) { e1 += aA1 * (1.3 - e1); if (e1 >= 1) { e1 = 1; f1 = 3; } }
    else if (f1 == 4) { e1 -= aR1 * e1; if (e1 < 1e-5) { e1 = 0; f1 = 0; } }
    V[eg1] = -5 * (1 - e1); V[eg1Rev] = 5 * (1 - e1);                                  // (a) -5 V a 0 V e +5 V a 0 V
    // EG2 (0 parado, 1 ataque, 2 decaimento/sustentação, 3 release); HOLD adia o release depois que o gatilho acaba (b)
    if (trig != tr2) { tr2 = trig; if (trig) { f2 = 1; t2 = 0; } else t2 = nH2 > 0 ? nH2 : 0.5; }
    if (!trig && t2 > 0 && (t2 -= 1) <= 0) { t2 = 0; if (f2) f2 = 3; }
    if (f2 == 1) { e2 += aA2 * (1.3 - e2); if (e2 >= 1) { e2 = 1; f2 = 2; } }
    else if (f2 == 2) e2 += aD2 * (sus - e2);
    else if (f2 == 3) { e2 -= aR2 * e2; if (e2 < 1e-5) { e2 = 0; f2 = 0; } }
    V[eg2Rev] = 5 * (1 - e2);
    // teclado com portamento (c: RC sobre a tensão em Hz/V)
    cv += aPorta * (cvT - cv); V[kbdCv] = cv;
    // ruído branco e rosa, 5 Vp-p (a); roda e botão
    const double wn = ruido(sem);
    pk[0] = 0.99765 * pk[0] + wn * 0.0990460; pk[1] = 0.96300 * pk[1] + wn * 0.2965164; pk[2] = 0.57000 * pk[2] + wn * 1.0526913;
    double rosa = (pk[0] + pk[1] + pk[2] + wn * 0.1848) * 0.32; rosa = rosa > 1 ? 1 : rosa < -1 ? -1 : rosa;
    V[white] = 2.5 * wn; V[pink] = 2.5 * rosa;
    V[roda] = 5 * p.roda; V[botao] = p.botao ? 0 : 5;                                  // (a) -5 a +5 V; botão para o terra
    // sample & hold: amostra quando o relógio vai ao terra (b)
    const bool ck = tem(shClock) && em(shClock) < 2.5;
    if (ck && !shCk) { const double x = tem(shIn) ? em(shIn) : 0; sh = x > 5 ? 5 : x < -5 ? -5 : x; }
    shCk = ck; V[shOut] = sh;
    // VCA de modulação (c: linear, 0 a +5 V no controle)
    { const double ct = tem(vcaCtl) ? em(vcaCtl) : 0, x = tem(vcaIn) ? em(vcaIn) : 0; V[vcaOut] = x * (ct < 0 ? 0 : ct > 5 ? 1 : ct / 5); }
    // altura: VCOs lineares em Hz/V (a); FREQ e TOTAL em oitavas por volt (a)
    const double cv12 = tem(vco12Cv) ? em(vco12Cv) : cv, cv2 = tem(vco2Cv) ? em(vco2Cv) : cv12, vTot = tem(total) ? em(total) : V[mgTri];
    const double fm = p.fmMg / 10 * vTot + p.fmEg1 / 10 * (tem(freq) ? em(freq) : V[eg1]) + p.tune / 60;
    double inc1 = F_REF * (cv12 > 0 ? cv12 : 0) * std::pow(2, fm + p.vco1Scale - 2) / fsOS;
    double inc2 = F_REF * (cv2 > 0 ? cv2 : 0) * std::pow(2, fm + p.vco2Scale - 1 + p.pitch / 5 + DESAFINA2 / 1200) / fsOS;
    if (inc1 > 0.2) inc1 = 0.2;
    if (inc2 > 0.2) inc2 = 0.2;
    // corte dos filtros: knob + MG/T.EXT + EG2/EXT, 2 oitavas por volt (a)
    corte(hp, hpHz * std::pow(2, 2 * (p.hpMg / 10 * vTot + p.hpEg2 / 10 * (tem(hpCv) ? em(hpCv) : 5 * e2))));
    corte(lp, lpHz * std::pow(2, 2 * (p.lpMg / 10 * vTot + p.lpEg2 / 10 * (tem(lpCv) ? em(lpCv) : 5 * e2))));
    const double ext = tem(extSig) ? em(extSig) / 1.5 * U_VCO : 0;                     // (a) 3 Vp-p de entrada
    // osciladores e filtros a 4x
    double a[OS];
    for (int q = 0; q < OS; q++) {
      ph1 += inc1; if (ph1 >= 1) ph1 -= 1;
      ph2 += inc2; if (ph2 >= 1) ph2 -= 1;
      const double rd = ruido(sem2);
      double o1 = 0, o2 = 0, pu = 0;
      if (w1 == 2 || w2 == 3) { pu = (ph1 < duty ? 1 : -1) + bl(ph1, inc1); double dd = ph1 - duty; if (dd < 0) dd += 1; pu -= bl(dd, inc1); }
      if (g1 > 0) o1 = w1 == 0 ? 1 - 4 * std::abs(ph1 - 0.5) : w1 == 1 ? 2 * ph1 - 1 - bl(ph1, inc1) : w1 == 2 ? pu : rd;
      if (g2 > 0) {
        if (w2 == 0) o2 = 2 * ph2 - 1 - bl(ph2, inc2);
        else {                                                                         // (b) pulso fixo de 25 %
          const double l2 = w2 == 2 ? 0.25 : 0.5; double q2 = (ph2 < l2 ? 1 : -1) + bl(ph2, inc2), dd = ph2 - l2; if (dd < 0) dd += 1;
          q2 -= bl(dd, inc2); o2 = w2 == 3 ? -pu * q2 : q2;                            // (c) "ring": OU-exclusivo do pulso do VCO 1 com a quadrada do VCO 2
        }
      }
      const double x = U_VCO * (g1 * o1 + g2 * o2) + ext + 2e-7 * rd;                  // o resíduo de ruído dá partida na auto-oscilação
      a[q] = k35(lp, k35(hp, 0, x) / K1, 0);
    }
    const double b0 = d1.par(a[0], a[1]), b1 = d1.par(a[2], a[3]), yf = d2.par(b0, b1);
    // VCA principal: EG2 mais INITIAL GAIN (a); volume; limitador suave de segurança (c)
    double ga = e2 + (tem(initGain) ? (em(initGain) > 0 ? em(initGain) / 5 : 0) : 0); if (ga > 2) ga = 2;
    double o = yf * G_SAIDA * ga * gVol;
    if (o > 0.7) o = 0.7 + 0.3 * std::tanh((o - 0.7) / 0.3); else if (o < -0.7) o = -0.7 - 0.3 * std::tanh((-o - 0.7) / 0.3);
    L[i] = R[i] = (float) o; V[phones] = o;                                            // (a) saída de sinal de 2 Vp-p
    // processador de sinal externo: amplificador, passa-faixa, conversor F-V, seguidor de envelope, gatilho (a); detalhes (c)
    double ea = tem(espIn) ? em(espIn) * espG : 0; if (ea > 5) ea = 5; else if (ea < -5) ea = -5;
    esp.hp += espAL * (ea - esp.hp); const double eh = ea - esp.hp; esp.lp += espAH * (eh - esp.lp); const double eb = esp.lp;
    esp.cont++;
    if (eb < -0.1) esp.arm = true;
    else if (eb > 0.1 && esp.arm) { esp.arm = false; const double f = fs / esp.cont; esp.cont = 0; if (f > 20 && f < 5000) { const double t = f / F_REF * espAdj; esp.cv += 0.5 * ((t > 8.4 ? 8.4 : t) - esp.cv); } }
    const double ab = eb < 0 ? -eb : eb; esp.env += (ab > esp.env ? aEnvA : aEnvR) * (ab - esp.env);
    const double ev = esp.env * 2 > 5 ? 5 : esp.env * 2;
    if (ev > espThr) esp.trig = true; else if (ev < 0.8 * espThr) esp.trig = false;
    V[espAmp] = ea; V[espBpf] = eb; V[espCv] = esp.cv; V[espEnv] = ev; V[espTrig] = esp.trig ? 0 : 5;
    if (ea > 4.5 || ea < -4.5) pkLed = 2400;
  }
  if (pkLed > 0) pkLed -= n;
}

}  // namespace ms20
