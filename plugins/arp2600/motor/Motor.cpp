#include "Motor.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace arp {

namespace {
#define ARP_T(n) #n,
#define ARP_TE(n, s) #n,
#define ARP_N(n, s) S::s,
const char* const SAIDAS[] = {ARP_SAIDAS(ARP_T)};
const char* const ENTRADAS[] = {ARP_ENTRADAS(ARP_TE)};
const int NORMAL[] = {ARP_ENTRADAS(ARP_N)};
const comum::Campo<Parametros> CAMPOS[] = {ARP_PARAMS(CAMPO_TABELA)};

constexpr double PI = 3.14159265358979323846, LN2 = 0.6931471805599453;
constexpr double TRILHO = 12;            // (c) as saídas dos módulos ceifam em ±12 V
constexpr double SAIDA_V = 0.17;         // (c) volts -> escala digital na saída estéreo
constexpr double FINO_ST = 6;            // (c) FINE TUNE: ±6 semitons
constexpr int BLOCO = 128;               // a deriva dos VCOs é sorteada a cada 128 amostras, como na página

double freqHz(double pos, bool lf) { return (lf ? 0.03 : 10) * std::pow(1000, pos); }   // (a) 10 Hz..10 kHz; LF 0,03..30 Hz; (c) lei exponencial
double tempoEnv(double pos) { return 0.002 * std::pow(5000, pos); }                      // (b) 2 ms a 10 s; (c) lei exponencial
double clockHz(double pos) { return 0.2 * std::pow(120, pos); }                          // (b) 0,2 a 24 Hz
double lagS(double pos) { return 0.0005 * std::pow(1000, pos); }                         // (b) tempo de subida 0,5 a 500 ms
double resK(double r) { return r <= 0.5 ? 8 * r : 4 + 4 * (r - 0.5); }                   // (b) oscila a partir do meio do curso; (c) resto da curva
inline double blep(double t, double dt) {                                                // correção polinomial de um degrau; t = fase 0..1
  if (t < dt) { t /= dt; return t + t - t * t - 1; }
  if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
  return 0;
}
inline double ceifa(double v) { return v > TRILHO ? TRILHO : v < -TRILHO ? -TRILHO : v; }
inline double sorteia(int32_t& s) { s = (int32_t) ((uint32_t) s * 1664525u + 1013904223u); return s / 2147483648.0; }
inline double suave(double x) { return x > 0.7 ? 0.7 + 0.3 * std::tanh((x - 0.7) / 0.3) : x < -0.7 ? -0.7 - 0.3 * std::tanh((-x - 0.7) / 0.3) : x; }
}  // namespace

int saida(const char* jack) {
  if (std::strncmp(jack, "mult", 4) == 0 && jack[4] >= '1' && jack[4] <= '4' && !jack[5]) return S::mult;
  for (int i = 4; i < S::N; i++) if (std::strcmp(jack, SAIDAS[i]) == 0) return i;        // as quatro primeiras não têm jack
  return -1;
}
int entrada(const char* jack) {
  const size_t n = std::strlen(jack);
  for (int i = 0; i < E::N; i++) if (std::strcmp(jack, ENTRADAS[i]) == 0 || (std::strncmp(jack, ENTRADAS[i], n) == 0 && std::strcmp(ENTRADAS[i] + n, "_i") == 0)) return i;
  return -1;
}
double Parametros::*campo(const char* nome) { return comum::achaCampo(CAMPOS, nome); }

void Motor::prepara(double taxa) {
  fs = taxa; fo = fs * OS;
  o.fill(0); o[S::p10] = 10; o[S::m10] = -10;
  ph = {0.1, 0.37, 0.71}; der.fill(0); seed = 0x1234567; pk.fill(0); red = ckPh = 0; ckAnt = false;
  presa.fill(false); presas = 0; kv = kAlvo = gateK = 0; trigN = 0; manualOn = false;
  adsr = ar = 0; fase = 0; efA = efB = lagV = rmHa = rmHb = fhp = G = 0; gAntF = -1; cvAntF = 0; semCorte = true; s.fill(0);
  const double ms[2] = {37, 43}, aps[2][3] = {{5.3, 7.9, 11.3}, {4.1, 6.7, 9.7}};
  const auto tam = [this](double m) { return (size_t) std::floor(m * fs / 1000 + 0.5); };
  for (int n = 0; n < 2; n++) {
    auto& l = linhas[(size_t) n]; l.b.assign(tam(ms[n]), 0.0f); l.i = 0; l.lp = 0; size_t volta = l.b.size();
    for (int a = 0; a < 3; a++) { auto& x = l.ap[(size_t) a]; x.b.assign(tam(aps[n][a]), 0.0f); x.i = 0; volta += x.b.size(); }
    l.g = std::pow(10, -3 * ((double) volta / fs) / 2.0);                                // (c) alvo de ~2 s para 60 dB, contando os passa-tudos
  }
  mHp = mLp = 0; mKHp = 1 - std::exp(-2 * PI * 150 / fs); mKLp = 1 - std::exp(-2 * PI * 4500 / fs); mKDamp = 1 - std::exp(-2 * PI * 3500 / fs);
  // decimador 2:1 (FIR de meia banda, janela de Blackman)
  constexpr int N = 47; double soma = 0;
  for (int i = 0; i < N; i++) {
    const double q = i - (N - 1) / 2, w = 0.42 - 0.5 * std::cos(2 * PI * i / (N - 1)) + 0.08 * std::cos(4 * PI * i / (N - 1));
    h[(size_t) i] = (q == 0 ? 0.5 : std::sin(PI * q * 0.5) / (PI * q)) * w; soma += h[(size_t) i];
  }
  for (auto& x : h) x /= soma;
  bL.fill(0); bR.fill(0); bi = 0; dcL = dcR = 0; falta = 0;
  religa(); atualiza();
}

// refaz a tabela "de onde cada entrada lê": cabo, se houver; senão o sinal pré-ligado
void Motor::religa() {
  revLigado = false;
  for (size_t i = 0; i < E::N; i++) { I[i] = cabo[i] >= 0 ? cabo[i] : NORMAL[i]; if (cabo[i] == S::rev) revLigado = true; }
}

void Motor::atualiza() {
  const auto k1 = [this](double t) { return 1 - std::exp(-1 / (std::max(t, 1e-5) * fo)); };
  base = {freqHz(p.f1, p.lf1 != 0) * std::pow(2, p.fine1 * FINO_ST / 12), freqHz(p.f2, p.lf2 != 0) * std::pow(2, p.fine2 * FINO_ST / 12), freqHz(p.f3, p.lf3 != 0) * std::pow(2, p.fine3 * FINO_ST / 12)};
  fBase = freqHz(p.ff, false) * std::pow(2, p.ffine * FINO_ST / 12);
  k = resK(p.res);
  kA = k1(tempoEnv(p.atk) / 1.466); kD = k1(tempoEnv(p.dec) / 4.6); kR = k1(tempoEnv(p.rel) / 4.6);
  kArA = k1(tempoEnv(p.arA) / 1.466); kArR = k1(tempoEnv(p.arR) / 4.6);
  kLag = k1(lagS(p.lag) / 2.2);
  kEf = k1(0.0068);                                        // (b) 10 ms até 50%, 30 ms até 90%
  kPorta = p.porta > 0.001 ? k1(0.5 * p.porta * p.porta) : 1;   // (c) constante de tempo de 0 a 0,5 s
  dCk = clockHz(p.shRate) / fo;
  gPre = p.preGain * (p.preRange >= 2 ? 1000 : p.preRange >= 1 ? 100 : 10);
  kHa = k1(0.235); kHb = k1(0.090);                        // (b) acoplamento AC do ring mod
  kHf = k1(1 / (2 * PI * 5));                              // (c) passa-altas de 5 Hz na entrada do filtro
  kRed = k1(1 / (2 * PI * 20));
  alvoTecla();
  for (size_t v = 0; v < 3; v++) afin[v] = base[v] * std::pow(2, der[v] / 1200);
}

bool Motor::alvoTecla() {                                  // (c) prioridade para a nota mais grave
  for (int n = 0; n < 128; n++) if (presa[(size_t) n]) { kAlvo = (n - 36) / 12.0 * p.interval + p.tune; return true; }   // (a) 1 V/oitava; (c) 0 V no dó mais grave
  return false;
}
void Motor::notaOn(int n, int) {
  if (n < 0 || n > 127) return;
  const bool antes = presas > 0; if (!presa[(size_t) n]) { presa[(size_t) n] = true; presas++; }
  alvoTecla();
  if (!antes) { trigN = (int) std::floor(0.0005 * fo + 0.5); if (p.porta <= 0.001) kv = kAlvo; }   // (b) trigger só de nenhuma tecla para uma tecla; pulso de 0,5 ms
  gateK = 10;                                              // (b) gate de +10 V
}
void Motor::notaOff(int n) {
  if (n < 0 || n > 127) return;
  if (presa[(size_t) n]) { presa[(size_t) n] = false; presas--; }
  gateK = alvoTecla() ? 10 : 0;
}
void Motor::panico() { presa.fill(false); presas = 0; gateK = 0; manualOn = false; }

double Motor::mola(double x) {
  mHp += (x - mHp) * mKHp; x -= mHp;
  mLp += (x - mLp) * mKLp; x = mLp;
  double soma = 0;
  for (auto& l : linhas) {
    double v = x + l.b[l.i] * l.g;
    for (auto& a : l.ap) { const double d = a.b[a.i], y = d - 0.6 * v; a.b[a.i] = (float) (v + 0.6 * y); if (++a.i >= a.b.size()) a.i = 0; v = y; }
    l.lp += (v - l.lp) * mKDamp; v = l.lp;
    soma += l.b[l.i]; l.b[l.i] = (float) v; if (++l.i >= l.b.size()) l.i = 0;
  }
  return soma * 0.35;
}

// deriva lenta dos VCOs, (c): passeio aleatório limitado a ±2 cents
void Motor::sorteiaDeriva() {
  for (size_t v = 0; v < 3; v++) { der[v] = std::max(-2.0, std::min(2.0, der[v] + p.deriva * 0.02 * sorteia(seed))); afin[v] = base[v] * std::pow(2, der[v] / 1200); }
}

void Motor::processa(float* L, float* R, int n) {
  while (n > 0) {
    if (falta == 0) { sorteiaDeriva(); falta = BLOCO; }
    const int q = std::min(n, falta); bloco(L, R, q); L += q; R += q; n -= q; falta -= q;
  }
}

void Motor::bloco(float* L, float* R, int n) {
  const auto em = [this](int e) { return o[(size_t) I[(size_t) e]]; };
  constexpr double fMax = 20000;
  const bool lf1 = p.lf1 != 0 && cabo[E::v1k] < 0, lf2 = p.lf2 != 0 && cabo[E::v2k] < 0, lf3 = p.lf3 != 0 && cabo[E::v3k] < 0, extCk = cabo[E::extClk] >= 0;
  const double pw2 = p.pw2 / 100, pw3 = p.pw3 / 100, gl = (1 - p.pan) / 2, gr = (1 + p.pan) / 2, cor = p.nCor, nNiv = p.nNiv * 2, kPi = PI / fo;
  for (int j = 0; j < n; j++) {
    for (int sub = 0; sub < OS; sub++) {
      // MULTIPLE e PREAMPLIFIER
      o[S::mult] = em(E::mult1_i) + em(E::mult2_i) + em(E::mult3_i) + em(E::mult4_i);
      o[S::pre] = ceifa(em(E::preIn) * gPre);
      // NOISE GENERATOR: branco -> rosa (-3 dB/oitava) -> "low freq" (-6 dB/oitava), (b)
      double w = sorteia(seed); w = (w + sorteia(seed)) * 1.2247;                        // soma de duas uniformes, desvio padrão 1
      pk[0] = 0.99886 * pk[0] + w * 0.0555179; pk[1] = 0.99332 * pk[1] + w * 0.0750759; pk[2] = 0.969 * pk[2] + w * 0.153852;
      pk[3] = 0.8665 * pk[3] + w * 0.3104856; pk[4] = 0.55 * pk[4] + w * 0.5329522; pk[5] = -0.7616 * pk[5] - w * 0.016898;
      const double rosa = (pk[0] + pk[1] + pk[2] + pk[3] + pk[4] + pk[5] + pk[6] + w * 0.5362) * 0.22; pk[6] = w * 0.115926;
      red += (w - red) * kRed; const double verm = red * 22;
      double nz = cor >= 0.5 ? rosa + (w - rosa) * (cor - 0.5) * 2 : verm + (rosa - verm) * cor * 2;
      nz *= 4.6 * nNiv; o[S::noise] = nz > 10 ? 10 : nz < -10 ? -10 : nz;                // (b) ceifa em 20 V pico a pico a partir de meio curso
      // INTERNAL CLOCK, SAMPLE & HOLD, ELECTRONIC SWITCH
      ckPh += dCk; if (ckPh >= 1) ckPh -= 1;
      o[S::clk] = ckPh < 0.5 ? 10 : 0;                                                   // (c) 0 / +10 V
      const bool ck = (extCk ? em(E::extClk) : o[S::clk]) > 1;
      if (ck && !ckAnt) o[S::sh] = ceifa(em(E::shIn) * p.shLvl);
      ckAnt = ck;
      const double cIn = em(E::swC_i);
      o[S::swC] = ck ? em(E::swA_i) : em(E::swB_i); o[S::swA] = ck ? cIn : 0; o[S::swB] = ck ? 0 : cIn;
      // teclado: KBD CV com portamento, gate e trigger
      kv += (kAlvo - kv) * kPorta; o[S::kbd] = kv;
      o[S::gate] = gateK; if (trigN > 0) { trigN--; o[S::trig] = 10; } else o[S::trig] = 0;
      // envelopes; (a) chave: S/H GATE (relógio pré-ligado) ou teclado, e MANUAL START
      const bool g = manualOn || (p.gateSw != 0 ? em(E::shGate) > 1 : gateK > 0);
      if (!g) { fase = 0; adsr += (0 - adsr) * kR; }
      else if (fase == 0) fase = 1;
      else if (fase == 1) { adsr += (13 - adsr) * kA; if (adsr >= 10) { adsr = 10; fase = 2; } }   // (c) carga RC em direção a 13 V
      else adsr += (p.sus * 10 - adsr) * kD;
      o[S::adsr] = adsr;
      if (g) { ar += (13 - ar) * kArA; if (ar > 10) ar = 10; } else ar += (0 - ar) * kArR;
      o[S::ar] = ar;
      // ENVELOPE FOLLOWER, LAG, INVERTERS
      double x = std::abs(em(E::efIn)) * p.ef * 20;
      efA += (x - efA) * kEf; efB += (efA - efB) * kEf; o[S::ef] = efB > 10 ? 10 : efB;
      lagV += (em(E::lagIn) - lagV) * kLag; o[S::lag] = lagV;
      o[S::inv1] = ceifa(-(em(E::vp1) + p.vp2 * em(E::vp2) + em(E::vp3) + p.vp4 * em(E::vp4)));
      o[S::inv2] = ceifa(-(em(E::vp5) + p.vp6 * em(E::vp6)));
      // VCO-1: serra e quadrada, 0 a +10 V (a)
      double f = afin[0] * std::exp(LN2 * ((lf1 ? 0 : em(E::v1k)) + p.v1b * em(E::v1b) + p.v1c * em(E::v1c) + p.v1d * em(E::v1d)));
      double dt = (f > fMax ? fMax : f) / fo, t = ph[0] + dt; if (t >= 1) t -= 1;
      ph[0] = t; o[S::v1saw] = 5 * (2 * t - blep(t, dt));
      double t2 = t + 0.5; if (t2 >= 1) t2 -= 1;
      o[S::v1sq] = 5 * ((t < 0.5 ? 2 : 0) + blep(t, dt) - blep(t2, dt));
      // VCO-2: triângulo e seno ±5 V (c), serra e pulso 0 a +10 V
      f = afin[1] * std::exp(LN2 * ((lf2 ? 0 : em(E::v2k)) + p.v2b * em(E::v2b) + p.v2c * em(E::v2c) + p.v2d * em(E::v2d)));
      dt = (f > fMax ? fMax : f) / fo; t = ph[1] + dt; if (t >= 1) t -= 1;
      ph[1] = t; o[S::v2saw] = 5 * (2 * t - blep(t, dt));
      o[S::v2tri] = 5 - 20 * std::abs(t - 0.5);
      o[S::v2sin] = 5 * std::sin(2 * PI * t);
      double wd = pw2 + p.pwm2 * em(E::v2pwm) * 0.08; wd = wd < 0.05 ? 0.05 : wd > 0.95 ? 0.95 : wd;   // (c) 8% por volt, limites 5% e 95%
      t2 = t + 1 - wd; if (t2 >= 1) t2 -= 1;
      o[S::v2pul] = 5 * ((t < wd ? 2 : 0) + blep(t, dt) - blep(t2, dt));
      // VCO-3: serra e pulso
      f = afin[2] * std::exp(LN2 * ((lf3 ? 0 : em(E::v3k)) + p.v3b * em(E::v3b) + p.v3c * em(E::v3c) + p.v3d * em(E::v3d)));
      dt = (f > fMax ? fMax : f) / fo; t = ph[2] + dt; if (t >= 1) t -= 1;
      ph[2] = t; o[S::v3saw] = 5 * (2 * t - blep(t, dt));
      t2 = t + 1 - pw3; if (t2 >= 1) t2 -= 1;
      o[S::v3pul] = 5 * ((t < pw3 ? 2 : 0) + blep(t, dt) - blep(t2, dt));
      // RING MODULATOR: A x B / 5 (b); em AUDIO as entradas passam por acoplamento AC
      double a = p.rmA * em(E::rmA), b = p.rmB * em(E::rmB);
      rmHa += (a - rmHa) * kHa; rmHb += (b - rmHb) * kHb;
      if (p.rmDC == 0) { a -= rmHa; b -= rmHb; }
      o[S::rm] = ceifa(a * b / 5);
      // VCF: escada de 4 polos, 24 dB/oitava (b). Integração trapezoidal com a realimentação resolvida sem atraso; a saturação (c) fica na entrada.
      x = p.fa1 * em(E::fa1) + p.fa2 * em(E::fa2) + p.fa3 * em(E::fa3) + p.fa4 * em(E::fa4) + p.fa5 * em(E::fa5);
      fhp += (x - fhp) * kHf; x -= fhp;
      const double cv = em(E::fk) + p.fc2 * em(E::fc2) + p.fc3 * em(E::fc3);
      if (semCorte || cv != cvAntF || fBase != gAntF) {
        double fc = fBase * std::exp(LN2 * cv); fc = fc < 1 ? 1 : fc > 20000 ? 20000 : fc;   // (b) cerca de 1 Hz a 20 kHz com tensão de controle
        const double gg = std::tan(kPi * fc); G = gg / (1 + gg); cvAntF = cv; gAntF = fBase; semCorte = false;
      }
      const double G1 = 1 - G;
      x += 1e-5 * sorteia(seed);                                                         // ruído térmico: semente da auto-oscilação
      const double Sg = G1 * (G * G * G * s[0] + G * G * s[1] + G * s[2] + s[3]);
      double y = 10 * std::tanh((x - k * Sg) / (1 + k * G * G * G * G) * 0.1);
      for (auto& q : s) { const double v = (y - q) * G; y = v + q; q = y + v; }
      o[S::vcf] = ceifa(y);
      // VCA: ganho = inicial + linear/10 + exponencial (10 dB por volt, 10 V = 1), limitado a 0..1 (b)(c)
      const double ve = p.vexp * em(E::vexp);
      double ga = p.gain0 + p.vlin * em(E::vlin) * 0.1 + (ve > 0.02 ? std::exp((ve - 10) * 1.151293) : 0);
      ga = ga < 0 ? 0 : ga > 1 ? 1 : ga;
      o[S::vca] = ceifa((p.va1 * em(E::va1) + p.va2 * em(E::va2)) * ga);
      // MIXER, PAN, REVERBERATOR, saídas
      a = p.m1 * em(E::mx1); b = p.m2 * em(E::mx2); o[S::mixA] = a; o[S::mixB] = b; o[S::mix] = ceifa(a + b);
      if (sub == 0) o[S::rev] = mola(em(E::revIn));
      const double pn = em(E::panIn), rv = revLigado ? 0 : o[S::rev];                    // (b) um cabo na saída do reverb tira a mola da saída principal
      const double sl = ceifa(pn * gl + em(E::inL) + p.revL * rv), sr = ceifa(pn * gr + em(E::inR) + p.revR * rv);
      o[S::outL] = sl; o[S::outR] = sr;
      bi = (bi + 1) & 63; bL[(size_t) bi] = sl; bR[(size_t) bi] = sr;
    }
    // decimação 2:1, bloqueio de DC (20 Hz) e limitador suave (c): linear até 0,7 e nunca passa de 1
    double accL = 0, accR = 0;
    for (int m = 0; m < 47; m++) { const size_t q = (size_t) ((bi - m) & 63); accL += h[(size_t) m] * bL[q]; accR += h[(size_t) m] * bR[q]; }
    dcL += (accL - dcL) * 0.0026; dcR += (accR - dcR) * 0.0026;
    L[j] = (float) suave((accL - dcL) * SAIDA_V); R[j] = (float) suave((accR - dcR) * SAIDA_V);
  }
}

}  // namespace arp
