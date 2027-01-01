#include "Motor.h"

#include <algorithm>
#include <cmath>

namespace jup {

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr int OS = 2, NOTA_CENTRAL = 60;                   // vozes a 2x a taxa; (a) o KEY FOLLOW do VCF é centrado no Dó central
constexpr double CORTE_BASE = 442, G_VOZ = 1.6, RES_MAX = 3.6, DRIVE = 0.35, COMP_RES = 0.6;   // (a, c, c, c, c), ver a página

// leis dos controles, escala 0 a 10
double tAtaque(double x) { return 0.001 * std::pow(5000, x / 10); }
double tDecai(double x) { return 0.001 * std::pow(10000, x / 10); }
double lfoHz(double x) { return 0.05 * std::pow(800, x / 10); }
double arpHz(double x) { return std::pow(20, x / 10); }
double portSeg(double x) { return x <= 0 ? 0 : 3 * std::pow(x / 10, 2); }
double hpfHz(double x) { return 15 * std::pow(2, 9 * x / 10); }
constexpr double VCA_LFO[4] = {0, 0.15, 0.35, 0.6};
namespace oit { constexpr double env = 3, lfoVco = 1, cross = 0.3, corteEnv = 6, corteLfo = 2, bender = 1, benderVcf = 2, perfVco = 0.5, perfVcf = 1; }

double blep(double t) {                                    // resíduo de um degrau limitado em banda, t de -2 a 2 amostras
  if (t < -1) { const double a = t + 2; return a * a * a * a / 12; }
  if (t < 0) return 1 + (4 * t - 2 * t * t * t - 0.75 * t * t * t * t) / 3;
  if (t < 1) return -1 + (4 * t - 2 * t * t * t + 0.75 * t * t * t * t) / 3;
  const double a = 2 - t; return -a * a * a * a / 12;
}
double bl(double ph, double inc) { return ph < 2 * inc ? blep(ph / inc) : ph > 1 - 2 * inc ? blep((ph - 1) / inc) : 0; }
double th(double x) { return x > 3 ? 1 : x < -3 ? -1 : x * (27 + x * x) / (27 + 9 * x * x); }

constexpr comum::Campo<Patch> CP[] = {
#define P_(nome, padrao) {#nome, &Patch::nome},
  JUP_PATCH(P_)
#undef P_
};
constexpr comum::Campo<Global> CG[] = {
#define G_(nome, padrao) {#nome, &Global::nome},
  JUP_GLOBAL(G_)
#undef G_
};
}  // namespace

double Patch::*campoPatch(const char* nome) { return comum::achaCampo(CP, nome); }
double Global::*campoGlobal(const char* nome) { return comum::achaCampo(CG, nome); }

Motor::MeiaBanda::MeiaBanda() {                            // decimador 2:1 de meia banda (janela de Kaiser)
  const auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
  double soma = 0.5;
  for (int k = 1; k <= 29; k += 2) { h[k] = std::sin(PI * k / 2) / (PI * k) * i0(8 * std::sqrt(1 - (k / 29.5) * (k / 29.5))) / i0(8); soma += 2 * h[k]; }
  for (int k = 1; k <= 29; k += 2) h[k] /= soma;
  c = 0.5 / soma;
}
double Motor::MeiaBanda::par(double x, double y) {
  b[pos] = x; b[(pos + 1) & 127] = y; pos = (pos + 2) & 127;
  const int m = pos - 30; double o = c * b[m & 127];
  for (int q = 1; q <= 29; q += 2) o += h[q] * (b[(m - q) & 127] + b[(m + q) & 127]);
  return o;
}

Motor::Motor(double taxa) {
  for (int i = 0; i < 8; i++) { auto& v = vozes[(size_t) i]; v.i = i; v.sec = i < 4 ? 0 : 1; }
  prepara(taxa);
}
void Motor::prepara(double taxa) {
  panico(); fs = taxa; fo = taxa * OS; dec = MeiaBanda(); rise = 0; idade = 0; ultimo[0] = ultimo[1] = -1; sem = 98765;
  lfo[0] = {0, 0, 0}; lfo[1] = {0.5, 0, 0}; ext = {};
  uint32_t s = 4242;
  for (auto& v : vozes) { v.sem = 1234 + v.i * 777; s = s * 1664525u + 1013904223u; v.det = deriva ? ((int32_t) s / 2147483648.0) * 3 : 0; }   // (c) deriva estática de até ±3 cents por voz
}
void Motor::afina() { deriva = false; for (auto& v : vozes) v.det = 0; }
void Motor::panico() {
  for (auto& v : vozes) v.zera();
  for (int s = 0; s < 2; s++) solo[s].n = uni[s].n = 0;
  fisicas.fill(false); arp.lista.n = 0; arp.tocando = -1;
}
void Motor::soltaTudo() { for (auto& v : vozes) if (v.act) { v.kd = v.held = false; v.f[0] = v.f[1] = 3; } for (int s = 0; s < 2; s++) solo[s].n = uni[s].n = 0; }

void Motor::poe(double Global::*c, double v) {
  const double antes = G.*c; G.*c = v;
  if (c == &Global::arpMode && v == 0) arpPara();
  if ((c == &Global::holdU || c == &Global::holdL) && antes != 0 && v == 0) for (auto& z : vozes) if (z.held && !z.kd && !holdDe(z)) { z.held = false; z.f[0] = z.f[1] = 3; }
  if (c == &Global::keyMode && antes != v) soltaTudo();
}
void Motor::soltaArpPreso() {
  if (G.keyMode == 1 ? G.holdL != 0 : G.holdU != 0 || G.holdL != 0) return;
  for (int k = arp.lista.n - 1; k >= 0; k--) if (const int n = arp.lista.v[(size_t) k]; !fisicas[(size_t) n]) arpRetira(n);
}

// ---- teclado: seções, vozes e modos de alocação ----
void Motor::notaOn(int n, int) {
  if (n < 0 || n > 127) return;
  fisicas[(size_t) n] = true;
  if (G.arpMode > 0 && (G.keyMode != 1 || n < G.split)) {  // (a) memoriza até 8 notas, na ordem tocada
    if (arp.lista.acha(n) < 0 && arp.lista.n < 8) arp.lista.poe(n);
    if (arp.lista.n == 1) { arp.fase = 0.999; arp.idx = 0; }
    return;
  }
  toca(n);
}
void Motor::notaOff(int n) {
  if (n < 0 || n > 127) return;
  fisicas[(size_t) n] = false;
  if (arp.lista.acha(n) >= 0) { if (!(G.keyMode == 1 ? G.holdL != 0 : G.holdU != 0 || G.holdL != 0)) arpRetira(n); return; }
  solta(n);
}
void Motor::toca(int n) { if (G.keyMode == 0) aloca(0, n); else if (G.keyMode == 2) { aloca(0, n); aloca(1, n); } else aloca(n >= G.split ? 0 : 1, n); }
void Motor::solta(int n) {
  for (int s = 0; s < 2; s++) {
    const double m = patchDe(s).assign;
    if (m == 2) { if (const int k = solo[s].acha(n); k >= 0) { solo[s].tira(k); soloAtualiza(s); } }
    else if (m == 3) { if (const int k = uni[s].acha(n); k >= 0) { uni[s].tira(k); uniAtribui(s); } }
  }
  for (auto& v : vozes) if (v.kd && v.keyN == n && patchDe(v.sec).assign < 2) soltaVoz(v);
}
void Motor::soltaVoz(Voz& v) { v.kd = false; if (holdDe(v)) v.held = true; else v.f[0] = v.f[1] = 3; }
void Motor::aloca(int sec, int n) {
  const double m = patchDe(sec).assign; const int de = poolDe(sec), ate = de + poolN();
  if (m <= 1) {
    if (m == 1) for (int i = de; i < ate; i++) if (auto& v = vozes[(size_t) i]; !v.kd && !v.held && v.act && v.f[1] == 3) { v.act = false; v.e[0] = v.e[1] = 0; v.f[0] = v.f[1] = 0; }   // (a) POLY 2: só a última nota cumpre o release
    Voz* b = nullptr; for (int i = de; i < ate; i++) if (auto& v = vozes[(size_t) i]; !v.kd && (!b || v.t < b->t)) b = &v;
    if (!b) return;                                        // (a) com todas as vozes presas, a nota nova não soa
    gatilho(*b, n, sec, true); b->keyN = n;
  } else if (m == 2) { solo[sec].poe(n); soloAtualiza(sec); }
  else { if (uni[sec].acha(n) < 0) uni[sec].poe(n); uniAtribui(sec); }
}
void Motor::soloAtualiza(int sec) {                        // (a) SOLO: uma voz por seção, prioridade para a nota mais grave
  const auto& l = solo[sec]; auto& v = vozes[(size_t) poolDe(sec)];
  if (!l.n) { soltaVoz(v); return; }
  const int g = *std::min_element(l.v.begin(), l.v.begin() + l.n); if (v.kd && v.n == g) return;
  const bool legato = v.kd; gatilho(v, g, sec, !legato); v.keyN = g;
}
void Motor::uniAtribui(int sec) {                          // (a) UNISON: todas as vozes numa tecla; 2 teclas, metade cada; até 1 voz por tecla
  const auto& l = uni[sec]; const int N = poolN(), de = poolDe(sec), K = std::min(l.n, N);
  int j = 0, resta = K ? N / K + (N % K > 0) : 0, c = resta;
  for (int k = 0; k < N; k++) {
    auto& v = vozes[(size_t) (de + k)];
    if (!K) { if (v.kd) soltaVoz(v); continue; }
    if (!resta) { j++; c = resta = N / K + (j < N % K); }
    resta--; const int n = l.v[(size_t) j];
    if (v.kd && v.n == n && v.ug == 1.0 / c) continue;
    gatilho(v, n, sec, true); v.ug = 1.0 / c; v.keyN = n;
  }
}
void Motor::gatilho(Voz& v, int n, int sec, bool retrig) {
  const auto& P = patchDe(sec); v.act = v.kd = true; v.held = false; v.n = n; v.t = ++idade; v.ug = 1; v.cc = 0;
  if (retrig) { v.f[0] = v.f[1] = 1; v.lfoT = 0; }
  const bool pt = P.port > 0 && (P.portMode == 2 || (P.portMode == 0 && sec == 0));
  v.port = pt && ultimo[sec] >= 0 ? (ultimo[sec] - n) / 12.0 : 0; ultimo[sec] = n;
}

// ---- arpejador (a): ordem tocada, UP / DOWN / U&D / RANDOM, RANGE 1 a 4; só o Lower em SPLIT ----
void Motor::arpRetira(int n) { const int k = arp.lista.acha(n); if (k < 0) return; arp.lista.tira(k); if (!arp.lista.n) arpPara(); }
void Motor::arpPara() { arpSolta(); arp.lista.n = 0; arp.idx = 0; }
void Motor::arpPasso() {
  arpSolta(); const auto& S = arp.lista; const int q = S.n, R = (int) G.arpRange, m = (int) G.arpMode; if (!q) return;
  int n;
  if (m == 4) { const int a = S.v[(size_t) ((int) std::floor((rnd() * 0.5 + 0.5) * q) % q)]; n = a + 12 * ((int) std::floor((rnd() * 0.5 + 0.5) * R) % R); }
  else {
    const int t = q * R, tam = m == 3 && t > 2 ? 2 * t - 2 : t; int k = arp.idx % tam; arp.idx = (arp.idx + 1) % tam;
    if (m == 2) k = t - 1 - k; else if (k >= t) k = 2 * t - 2 - k;             // (c) no U&D as pontas não se repetem
    n = S.v[(size_t) (k % q)] + 12 * (k / q);
  }
  arp.tocando = n; toca(n);
}

// ---- um envelope: ataque exponencial truncado, decaimento e release exponenciais (c) ----
void Motor::envTick(Voz& v, int i, double a, double d, double s, double r, double kf) {
  double e = v.e[i]; int f = v.f[i];
  if (f != 0 && (v.ek[i] <= 0 || v.ef[i] != f)) { v.ek[i] = 4; v.ef[i] = f; v.ec[i] = 1 - std::exp(-(f == 1 ? 1.466 / tAtaque(a) : 4.6 / tDecai(f == 2 ? d : r)) / (kf * fs)); }
  v.ek[i]--; const double c = v.ec[i];
  if (f == 1) { e += c * (1.3 - e); if (e >= 1) { e = 1; f = 2; } }
  else if (f == 2) e += c * (s / 10 - e);
  else if (f == 3) { e -= c * e; if (e < 1e-5) { e = 0; f = 0; } }
  v.e[i] = e; v.f[i] = f;
}

// parâmetros da voz, recalculados a cada 4 amostras
void Motor::calcula(Voz& v, const Patch& P, double lfoV, double lv) {
  const double e1 = P.pol1 != 0 ? -v.e[0] : v.e[0];
  const double base = (v.n - 69) / 12.0 + (v.det + G.tune * 50) / 1200 + v.port;
  const double mLfo = P.fmLfo / 10 * oit::lfoVco * lv, mEnv = P.fmEnv / 10 * oit::env * e1, perf = P.vcoMod != 0 ? P.lfoVco / 10 * oit::perfVco * lfoV * rise : 0;
  const double bend = G.bend * P.bendVco / 10 * oit::bender, dm1 = P.fmDest <= 1 ? mLfo + mEnv : 0, dm2 = P.fmDest >= 1 ? mLfo + mEnv : 0;
  const double o1 = base + (P.v1Range - 1) + dm1 + perf + (P.vco1Bend != 0 ? bend : 0);
  v.q.f1 = 440 * std::pow(2, o1) / fo;
  v.q.f2o = P.v2Low != 0 ? 0.1 * std::pow(2, P.v2Range / 36 * 8) / fo                                 // LOW FREQ: não segue o teclado (a)
                         : 440 * std::pow(2, base + (P.v2Range - 12) / 12 + P.v2Fine * 50 / 1200 + dm2 + perf + (P.vco2Bend != 0 ? bend : 0)) / fo;
  const double pw = P.pwmSrc == 1 ? 0.5 * (1 - 0.9 * P.pwm / 10) : P.pwmSrc == 0 ? 0.5 + 0.45 * P.pwm / 10 * lv : 0.5 - 0.45 * P.pwm / 10 * e1;
  v.q.w = std::max(0.03, std::min(0.97, pw));
  const double cEnv = P.envMod / 10 * oit::corteEnv * (P.envSrc == 0 ? e1 : v.e[1]);
  const double oc = (P.cut - 5) + P.key / 10 * 1.2 * (v.n - NOTA_CENTRAL) / 12 + cEnv + P.vcfLfo / 10 * oit::corteLfo * lv
    + (P.vcfMod != 0 ? P.lfoVcf / 10 * oit::perfVcf * lfoV * rise : 0) + (P.vcfBend != 0 ? G.bend * P.bendVcf / 10 * oit::benderVcf : 0);
  const double fc = std::min(0.12 * fo, std::max(5.0, CORTE_BASE * std::pow(2, oc)));
  const double wF = 2 * PI * fc / fo, tp = std::tan(PI / 4 - wF / 4);                                 // ressonância no corte, ver a página
  v.q.gF = 1 - tp / (std::sin(wF) + tp * std::cos(wF)); v.q.kRes = RES_MAX * P.res / 10; v.q.comp = 1 + COMP_RES * v.q.kRes;
  const double gH = std::tan(PI * std::min(0.45 * fo, hpfHz(P.hpf)) / fo); v.q.GH = gH / (1 + gH);
  const double abre = std::min(1.0, P.cut / 0.4), m = P.mix / 10;                                     // (a) CUT OFF em LOW fecha o filtro até o silêncio
  v.q.g1 = std::min(1.0, 2 * (1 - m)); v.q.g2 = std::min(1.0, 2 * m); v.q.xm = P.cross * oit::cross;
  const double tr = P.vcaLfo != 0 ? 1 - VCA_LFO[(int) P.vcaLfo & 3] * 0.5 * (1 + lv) : 1;
  const double gb = G.keyMode == 0 ? 1 : v.sec == 0 ? std::min(1.0, G.balance / 5) : std::min(1.0, (10 - G.balance) / 5);   // (a) BALANCE só atua em DUAL e SPLIT
  v.q.vcaK = P.level / 10 * tr * G_VOZ * v.ug * gb * abre;
}

void Motor::processa(float* L, float* R, int n) {
  const double incL[2] = {lfoHz(patch[0].lfoRate) / fs, lfoHz(patch[1].lfoRate) / fs}, rs = 3 * patch[0].rise / 10, incA = arpHz(G.arpRate) / fs, gv = std::pow(G.volume / 10, 2);
  if (ext.inc <= 0) ext.passo = -1;
  for (int j = 0; j < n; j++) {
    for (int s = 0; s < 2; s++) {
      auto& l = lfo[s]; const double wv = patch[(size_t) s].lfoWave; l.ph += incL[s]; if (l.ph >= 1) { l.ph -= 1; l.sh = rnd(); }
      l.v = wv == 0 ? std::sin(2 * PI * l.ph) : wv == 1 ? 1 - 2 * l.ph : wv == 2 ? (l.ph < 0.5 ? 1 : -1) : l.sh;
    }
    rise = G.lfoBtn != 0 ? (rs <= 0 ? 1 : std::min(1.0, rise + 1 / (rs * fs))) : 0;
    if (G.arpMode > 0) {
      if (G.arpExt == 0) { if (arp.lista.n) { arp.fase += incA; if (arp.fase >= 1) { arp.fase -= 1; arpPasso(); } else if (arp.fase >= 0.5) arpSolta(); } }
      else if (ext.inc > 0) { const double x = ext.pos + j * ext.inc, q = std::floor(x + 1e-6); if (q != ext.passo) { ext.passo = q; arpPasso(); } else if (x - q >= 0.5) arpSolta(); }
      else arpSolta();
    }
    double a0 = 0, a1 = 0;
    for (auto& v : vozes) {
      if (!v.act) continue;
      const auto& P = patchDe(v.sec); const double lv0 = lfo[G.keyMode == 0 ? 0 : v.sec].v;
      const double k1 = P.k1 != 0 ? std::pow(2, -(v.n - NOTA_CENTRAL) / 24.0) : 1, k2 = P.k2 != 0 ? std::pow(2, -(v.n - NOTA_CENTRAL) / 24.0) : 1;
      if (!v.kd && !v.held && v.f[0] != 3 && v.f[0] != 0) v.f[0] = v.f[1] = 3;
      envTick(v, 0, P.a1, P.d1, P.s1, P.r1, k1); envTick(v, 1, P.a2, P.d2, P.s2, P.r2, k2);
      if (v.f[1] == 0) { v.act = false; continue; }
      v.lfoT += 1 / fs; const double dl = 4 * P.lfoDelay / 10, fade = dl <= 0 ? 1 : std::max(0.0, std::min(1.0, (v.lfoT - dl) / 0.05)), lv = lv0 * fade;
      if (v.port != 0) { const double t = portSeg(P.port); v.port = t <= 0 ? 0 : v.port * std::exp(-4.6 / (t * fs)); if (std::abs(v.port) < 1e-5) v.port = 0; }
      if (v.cc <= 0) { v.cc = 4; calcula(v, P, lv0, lv); }
      v.cc--;
      const auto q = v.q; const double vca = v.e[1] * q.vcaK; const int wv1 = (int) P.v1Wave, wv2 = (int) P.v2Wave; const bool sync = P.sync != 0, slp = P.slope != 0;
      double p1 = v.p1, p2 = v.p2, last2 = v.last2, s0 = v.s[0], s1 = v.s[1], s2 = v.s[2], s3 = v.s[3], hpS = v.hpS, t1 = v.ts1, t3 = v.ts3;
      const auto pulso = [](double p, double w, double inc) { double dd = p - w; if (dd < 0) dd += 1; return (p < w ? 1 : -1) + bl(p, inc) - bl(dd, inc); };
      for (int k = 0; k < OS; k++) {
        const double i1 = q.xm != 0 ? q.f1 * std::pow(2, q.xm * last2) : q.f1, i2 = q.f2o;
        p1 += i1; bool wrap = false; if (p1 >= 1) { p1 -= 1; wrap = true; }
        p2 += i2; if (p2 >= 1) p2 -= 1;
        if (wrap && sync) p2 = i1 > 0 ? p1 * (i2 / i1) : 0;   // (a) SYNC: o VCO-2 segue o VCO-1, sync rígido
        const double o1 = wv1 == 0 ? 1 - 4 * std::abs(p1 - 0.5) : wv1 == 1 ? 2 * p1 - 1 - bl(p1, i1) : pulso(p1, wv1 == 2 ? q.w : 0.5, i1);
        double o2;
        if (wv2 == 0) o2 = std::sin(2 * PI * p2); else if (wv2 == 1) o2 = 2 * p2 - 1 - bl(p2, i2); else if (wv2 == 2) o2 = pulso(p2, q.w, i2);
        else { v.sem = (int32_t) ((uint32_t) v.sem * 1664525u + 1013904223u); o2 = v.sem / 2147483648.0; }
        last2 = o2;
        double x = 0.5 * (q.g1 * o1 + q.g2 * o2);
        { const double vH = (x - hpS) * q.GH, lp = vH + hpS; hpS = lp + vH; x = x - lp; }
        const double u = th(x * q.comp * DRIVE - q.kRes * s3);
        s0 += q.gF * (u - s0); s1 += q.gF * (s0 - t1); t1 = th(s1); s2 += q.gF * (t1 - s2); s3 += q.gF * (s2 - t3); t3 = th(s3);
        const double y = (slp ? s3 : s1) * vca / DRIVE;
        if (k == 0) a0 += y; else a1 += y;
      }
      v.p1 = p1; v.p2 = p2; v.last2 = last2; v.s[0] = s0; v.s[1] = s1; v.s[2] = s2; v.s[3] = s3; v.hpS = hpS; v.ts1 = t1; v.ts3 = t3;
    }
    const double y = dec.par(a0, a1) * gv;
    L[j] = R[j] = (float) (y > 0.7 ? 0.7 + 0.3 * std::tanh((y - 0.7) / 0.3) : y < -0.7 ? -0.7 - 0.3 * std::tanh((-y - 0.7) / 0.3) : y);
  }
}

}  // namespace jup
