#include "Motor.h"

#include <algorithm>
#include <cmath>

namespace dx {

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr int FC = 49096, N = 8, MASK = 0xFFFFFF;          // taxa do núcleo (a)/(b); bloco de atualização; fase de 24 bits (c)
constexpr double LVMAX = 3840, LVMIN = 16;                 // nível do envelope, em 1/256 de oitava
constexpr double MODK = 4275.2, FBK = 2137.6, G_SAIDA = 0.6, AM_DB = 24;   // ver a página
double jsRound(double x) { return std::floor(x + 0.5); }

constexpr int TBL_OL[20] = {0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46};
int escalaOL(int ol) { return ol >= 20 ? 28 + ol : TBL_OL[ol]; }

// velocidade (5.4): tabelas do firmware (a)
constexpr int TMV[32] = {0x6E, 0x64, 0x5A, 0x55, 0x50, 0x4B, 0x46, 0x41, 0x3A, 0x36, 0x32, 0x2E, 0x2A, 0x26, 0x22, 0x1E, 0x1C, 0x1A, 0x18, 0x16, 0x14, 0x12, 0x10, 0x0E, 0x0C, 0x0A, 0x08, 0x06, 0x04, 0x02, 0x01, 0x00};
constexpr int TVS[32] = {0x00, 0x04, 0x0C, 0x15, 0x1E, 0x28, 0x2E, 0x34, 0x3A, 0x40, 0x46, 0x4C, 0x52, 0x58, 0x5E, 0x64, 0x67, 0x6A, 0x6D, 0x70, 0x72, 0x74, 0x76, 0x78, 0x7A, 0x7C, 0x7E, 0x80, 0x82, 0x83, 0x84, 0x85};
int velAtt(int vel, int kvs) { return (TVS[TMV[std::min(31, vel >> 2)] >> 2] * kvs) >> 3; }

// escala de teclado (5.5): tabelas do firmware (a)
constexpr int KLS_EXP[29] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 14, 16, 19, 23, 28, 33, 39, 47, 57, 67, 80, 95, 113, 134, 160, 190, 224, 255};
int klsUnid(int nota, const Op& op) {
  const int d = nota - (21 + op.bp); if (d == 0) return 0;
  const int curva = d < 0 ? op.lc : op.rc, prof = d < 0 ? op.ld : op.rd, g = std::min(43, (std::abs(d) + 1) / 3);
  const int t = curva == 0 || curva == 3 ? (g == 22 ? 178 : std::min(255, 8 * g)) : g < 29 ? KLS_EXP[g] : 255, v = (t * prof * 329) >> 15;
  return curva <= 1 ? -v : v;
}

// algoritmos (3.4): portadoras, pares "fonte destino" e realimentação {destino, fonte}
struct AlgTxt { const char* car; const char* mods; int fd, fs; };
constexpr AlgTxt ALG_TXT[32] = {
  {"13", "21435465", 6, 6}, {"13", "21435465", 2, 2}, {"14", "21325465", 6, 6}, {"14", "21325465", 6, 4}, {"135", "214365", 6, 6}, {"135", "214365", 6, 5}, {"13", "21435365", 6, 6}, {"13", "21435365", 4, 4},
  {"13", "21435365", 2, 2}, {"14", "21325464", 3, 3}, {"14", "21325464", 6, 6}, {"13", "21435363", 2, 2}, {"13", "21435363", 6, 6}, {"13", "21435464", 6, 6}, {"13", "21435464", 2, 2}, {"1", "2131514365", 6, 6},
  {"1", "2131514365", 2, 2}, {"1", "2131415465", 3, 3}, {"145", "21326465", 6, 6}, {"124", "31325464", 3, 3}, {"1245", "31326465", 3, 3}, {"1345", "21636465", 6, 6}, {"1245", "326465", 6, 6}, {"12345", "636465", 6, 6},
  {"12345", "6465", 6, 6}, {"124", "325464", 6, 6}, {"124", "325464", 3, 3}, {"136", "214354", 5, 5}, {"1235", "4365", 6, 6}, {"1236", "4354", 5, 5}, {"12345", "65", 6, 6}, {"123456", "", 6, 6}};
struct Alg { bool car[6] = {}; int mods[6][5] = {}, nm[6] = {}, fbDst = 5, fbSrc = 5, ncar = 0; };

struct Tabelas {
  int LS[1024], EXPM[1024], SENO64[64]; std::array<Alg, 32> ALG; double PE_NIV[100], PE_TAXA[100];
  Tabelas() {
    for (int n = 0; n < 1024; n++) { LS[n] = (int) jsRound(-std::log2(std::sin((n + 0.5) / 1024 * PI / 2)) * 1024); EXPM[n] = (int) jsRound(std::pow(2, -n / 1024.0) * 4096); }
    for (int i = 0; i < 64; i++) SENO64[i] = (int) jsRound(127 * std::sin(PI / 2 * (i + 0.5) / 64));
    for (size_t a = 0; a < 32; a++) {
      const auto& t = ALG_TXT[a]; auto& g = ALG[a]; g.fbDst = t.fd - 1; g.fbSrc = t.fs - 1;
      for (const char* c = t.car; *c; c++) { g.car[*c - '1'] = true; g.ncar++; }
      for (const char* c = t.mods; *c; c += 2) { const int d = c[1] - '1'; g.mods[d][g.nm[d]++] = c[0] - '1'; }
    }
    constexpr int ini[20] = {-128, -116, -104, -95, -85, -76, -68, -61, -56, -52, -49, -46, -43, -41, -39, -37, -35, -33, -32, -31}, fim[14] = {38, 40, 43, 46, 49, 53, 58, 65, 73, 82, 92, 103, 115, 127};
    for (int i = 0; i < 100; i++) { PE_NIV[i] = (i < 20 ? ini[i] : i < 86 ? i - 50 : fim[i - 86]) / 32.0; PE_TAXA[i] = (i <= 55 ? i + 1 : jsRound(56 * std::pow(255 / 56.0, (i - 55) / 44.0))) / 21.3; }   // pitch EG (4.6), taxas (c)
  }
};
const Tabelas T;
const double COMP[7] = {1, 1, 2, std::pow(2, 1.625), 4, std::pow(2, 2.375), std::pow(2, 2.625)};   // por número de portadoras (b)

// LFO (6.1)
constexpr double LFO_KN[11][2] = {{0, 0.0625}, {10, 1.56}, {20, 3.19}, {30, 4.81}, {40, 6.43}, {50, 7.99}, {60, 9.61}, {70, 16.4}, {80, 25.7}, {90, 38.2}, {99, 49.3}};
double lfoHz(int s) { for (int i = 1; i < 11; i++) if (s <= LFO_KN[i][0]) { const double a = LFO_KN[i - 1][0], fa = LFO_KN[i - 1][1], b = LFO_KN[i][0], fb = LFO_KN[i][1]; return fa + (fb - fa) * (s - a) / (b - a); } return 49.3; }
constexpr double PMS_TAB[8] = {0, 10, 20, 33, 55, 92, 153, 255}, AMS_FAT[4] = {0, 0.259, 0.427, 1.0};
double fase(double p) { return p - std::floor(p); }
}  // namespace

Patch inicial() {
  return {{{{96, 25, 25, 67}, {99, 75, 0, 0}, 39, 0, 0, 0, 0, 3, 0, 2, 99, 0, 1, 0, 7},
           {{95, 50, 35, 78}, {99, 0, 0, 0}, 39, 0, 0, 0, 0, 3, 0, 4, 62, 0, 14, 0, 7},
           {{95, 20, 20, 60}, {99, 80, 0, 0}, 39, 0, 0, 0, 0, 3, 0, 2, 99, 0, 1, 0, 10},
           {{95, 29, 20, 50}, {99, 95, 0, 0}, 39, 0, 0, 0, 0, 0, 0, 3, 78, 0, 1, 0, 7},
           {{95, 20, 20, 60}, {99, 80, 0, 0}, 39, 0, 0, 0, 0, 3, 0, 2, 99, 0, 1, 0, 4},
           {{95, 50, 35, 78}, {99, 0, 0, 0}, 39, 0, 0, 0, 0, 0, 0, 4, 56, 0, 1, 0, 7}},
          {99, 99, 99, 99}, {50, 50, 50, 50}, 4, 6, 1, 35, 0, 0, 0, 1, 0, 3, 24};
}

Motor::Motor(double taxa) { prepara(taxa); }
void Motor::Bq::faz(double fc, double taxa) {
  const double w = 2 * PI * fc / taxa, c = std::cos(w), a = std::sin(w) / (2 * std::sqrt(0.5)), a0 = 1 + a;
  b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - a) / a0; z1 = z2 = 0;
}
void Motor::prepara(double taxa) {
  for (auto& v : vozes) v = {};
  np = 0; ultima = -1; cont = 0; fs = taxa; razao = FC / fs; rf = 0; y.fill(0); volS = g.vol; lfoP = lfoT = atraso = fadeIn = 0; lfoSH = 0.5; sh = 17; semente = 12345; sub = 0;
  // filtro de saída (~16 kHz, 2 polos) e, se a taxa for menor que a do núcleo, anti-aliasing; o conjunto fica em -3 dB a 16 kHz (c)
  const double lim = std::min(0.46 * fs, 0.46 * FC); double fc1 = 16000;
  usaF2 = fs < FC * 0.999; f2.faz(lim, FC);
  if (usaF2) { const double x2 = std::pow(16000 / lim, 4), v = 2 / (1 + x2) - 1; fc1 = v > 0 ? 16000 / std::pow(v, 0.25) : 1e9; }
  f1.faz(std::min(fc1, 0.49 * FC), FC); usaF1 = !(fc1 > 0.49 * FC);
}
double Motor::rand() { semente ^= semente << 13; semente ^= semente >> 17; semente ^= semente << 5; return semente / 4294967296.0; }

void Motor::pedal(bool v) { sust = v; if (!v) for (auto& x : vozes) if (x.ativa && x.sus && !x.baixo) { x.sus = false; solta(x); } }
void Motor::panico() { for (auto& v : vozes) v.ativa = v.sus = v.baixo = false; np = 0; }
void Motor::soltaTudo() { for (auto& v : vozes) if (v.ativa && v.baixo) larga(v); np = 0; }
void Motor::tiraPressa(int n) { int k = 0; for (int i = 0; i < np; i++) if (pressas[(size_t) i] != n) pressas[(size_t) k++] = pressas[(size_t) i]; np = k; }

void Motor::notaOn(int n, int vel) {
  if (n < 0 || n > 127) return;
  if (p.lfoSync) lfoP = 0;
  lfoT = 0;
  if (const int a = 99 - p.lfoD; a >= 99) atraso = fadeIn = 0;
  else { const int v = (16 + (a & 15)) << (1 + (a >> 4)), v2 = std::max(0x80, v & 0xff80); const double un = 64 * 25190424.0 / 44100 + 1; atraso = 2147483648.0 / (un * v) * 64 / 44100; fadeIn = 2147483648.0 / (un * v2) * 64 / 44100; }   // (c) constante do Dexed
  if (g.mono) {
    auto& v = vozes[0]; tiraPressa(n); pressas[(size_t) np++] = n;
    const bool seg = v.ativa && v.baixo, pt = g.portaTime > 0;
    const int de = pt ? (g.portaModo == 0 ? (seg ? v.nota : -1) : (v.ativa ? v.nota : ultima)) : -1;   // FINGERED: só em notas ligadas; FULL TIME: sempre desliza
    inicia(v, n, vel, de, seg && pt && g.portaModo == 0);
  } else {
    Voz* v = nullptr; for (auto& x : vozes) if (!x.ativa) { v = &x; break; }
    if (!v) { v = &vozes[0]; for (auto& x : vozes) if (x.sid < v->sid) v = &x; }
    inicia(*v, n, vel, sust ? ultima : -1, false);
  }
  ultima = n;
}
void Motor::inicia(Voz& v, int n, int vel, int de, bool legato) {
  const int tr = p.tr - 24; const bool novo = !(v.ativa && legato);
  v.ativa = v.baixo = true; v.sus = false; v.nota = n; v.vel = vel; v.sid = ++cont;
  v.gl = g.portaTime > 0 && de >= 0 && de != n ? (de - n) / 12.0 : 0;
  for (int o = 0; o < 6; o++) {
    const auto& op = p.op[o]; v.kls[o] = klsUnid(n + tr, op); v.vAtt[o] = velAtt(vel, op.kvs);
    v.rsAdd[o] = (op.rs * std::max(0, std::min(31, (n + tr) / 3 - 7))) >> 3;
    if (novo) { v.ph[o] = p.sync ? 0 : (int) std::floor(rand() * 16777216); v.y1[o] = v.y2[o] = 0; if (!legato) v.eg[(size_t) o].lvl = LVMIN; avanca(v, o, 0); }
  }
  if (novo) { v.pl = T.PE_NIV[p.pl[3]]; pAvanca(v, 0); }
}
void Motor::notaOff(int n) {
  tiraPressa(n);
  if (g.mono) {
    auto& v = vozes[0];
    if (v.ativa && v.nota == n) { if (np) inicia(v, pressas[(size_t) np - 1], v.vel, v.nota, true); else larga(v); }
    return;
  }
  for (auto& v : vozes) if (v.ativa && v.baixo && v.nota == n) larga(v);
}
void Motor::solta(Voz& v) { for (int o = 0; o < 6; o++) avanca(v, o, 3); pAvanca(v, 3); }

// ---- envelopes ----
double Motor::alvo(const Voz& v, int o, int ix) const {
  const int ol = std::max(0, std::min(127, escalaOL(p.op[o].ol) + v.kls[o] - v.vAtt[o])) * 32;
  return std::max(LVMIN, std::min(LVMAX, 64.0 * (escalaOL(p.op[o].l[ix]) >> 1) + ol - 4256));
}
void Motor::avanca(Voz& v, int o, int ix) {
  auto& e = v.eg[(size_t) o]; e.ix = ix; e.feito = false; e.tgt = alvo(v, o, ix); e.sobe = e.tgt > e.lvl;
  if (e.sobe && e.lvl < 1700) e.lvl = 1700;                // salto no início do ataque (b)
  const int q = std::min(63, ((p.op[o].r[ix] * 41) >> 6) + v.rsAdd[o]);
  e.inc = (4 + (q & 3)) * std::pow(2, q >> 2) / 16384;     // 1/256 de oitava por amostra do núcleo (b)
  if (e.tgt == e.lvl) chegou(v, o);
}
void Motor::chegou(Voz& v, int o) { auto& e = v.eg[(size_t) o]; if (e.ix < 2) avanca(v, o, e.ix + 1); else e.feito = true; }
void Motor::stepEnv(Voz& v) {
  for (int o = 0; o < 6; o++) {
    auto& e = v.eg[(size_t) o]; e.tgt = alvo(v, o, e.ix);  // acompanha edições ao vivo
    if (e.feito) { e.lvl = e.tgt; continue; }
    double l = e.lvl;
    if (e.sobe) { l += e.inc * N * ((int) (4352 - l) >> 8); if (l >= e.tgt) { e.lvl = e.tgt; chegou(v, o); continue; } }
    else { l -= e.inc * N; if (l <= e.tgt) { e.lvl = e.tgt; chegou(v, o); continue; } }
    e.lvl = l;
  }
}
void Motor::pAvanca(Voz& v, int ix) {
  v.pix = ix; v.pfeito = false; v.palvo = T.PE_NIV[p.pl[ix]]; v.psobe = v.palvo > v.pl; v.pinc = T.PE_TAXA[p.pr[ix]] * N / FC;
  if (v.palvo == v.pl) pChegou(v);
}
void Motor::pChegou(Voz& v) { if (v.pix < 2) pAvanca(v, v.pix + 1); else v.pfeito = true; }
void Motor::pStep(Voz& v) {
  if (v.pfeito) return;
  v.pl += v.psobe ? v.pinc : -v.pinc;
  if (v.psobe ? v.pl >= v.palvo : v.pl <= v.palvo) { v.pl = v.palvo; pChegou(v); }
}

// ---- bloco: LFO, controladores, pitch, nível ----
double Motor::lfoOnda() const {
  const double ph = fase(lfoP);
  switch (p.lfoW) {
    case 0: return ph < 0.25 ? 4 * ph : ph < 0.75 ? 2 - 4 * ph : 4 * ph - 4;
    case 1: return 1 - 2 * ph;
    case 2: return 2 * ph - 1;
    case 3: return ph < 0.5 ? 1 : -1;
    case 4: { const int i = (int) std::floor(ph * 256), q = i >> 6, k = i & 63, s = T.SENO64[q & 1 ? 63 - k : k]; return (q & 2 ? -s : s) / 127.0; }
    default: return lfoSH;
  }
}
void Motor::blocoGlobal() {
  const double f0 = fase(lfoP); lfoP += lfoHz(p.lfoV) * N / FC;
  if (p.lfoW == 5 && fase(lfoP) < f0) { sh = (sh * 179 + 17) & 255; lfoSH = (sh - 127.5) / 127.5; }
  lfoT += (double) N / FC;
  const double fd = lfoT < atraso ? 0 : fadeIn > 0 && lfoT < atraso + fadeIn ? (lfoT - atraso) / fadeIn : 1, w = lfoOnda(), u = (w + 1) / 2;
  double xp = p.lfoPmd / 99.0, xa = p.lfoAmd / 99.0, xb = -1;
  for (size_t k = 0; k < NC; k++) { const auto& c = g.ctl[k]; const double x = g.cv[k] * c.range / 99; if (c.pitch) xp += x; if (c.amp) xa += x; if (c.bias) xb = std::max(xb, 0.0) + x; }
  dp = std::min(1.0, xp) * (PMS_TAB[p.pms] / 255) * w * fd; da = std::min(1.0, xa) * AM_DB * u * fd; bias = xb < 0 ? -1 : std::min(1.0, xb);   // (c) PMS 7 com PMD 99 = 1 oitava
  const int st = g.bendStep;
  bendOit = std::max(-1.0, std::min(1.0, (st > 0 ? jsRound(g.bend * 12 / st) * st : g.bend * g.bendRange) / 12));
}
void Motor::blocoVoz(Voz& v) {
  static const double L440 = std::log2(440.0);
  const auto& al = T.ALG[(size_t) p.alg]; stepEnv(v); pStep(v);
  if (v.gl != 0) {                                         // portamento: o desvio anda até zero em semitons por segundo (c)
    const double t = g.portaTime * 127 / 99.0, rate = 2100 * std::pow(2, -0.062 * t) / 12 * N / FC;
    v.gl = v.gl > 0 ? std::max(0.0, v.gl - rate) : std::min(0.0, v.gl + rate);
  }
  const double gl = g.gliss && v.gl != 0 ? jsRound(v.gl * 12) / 12 : v.gl;
  const double base = L440 + (v.nota + (p.tr - 24) - 69) / 12.0 + g.tune / 1200.0 + bendOit + v.pl + dp + gl;
  for (int o = 0; o < 6; o++) {
    const auto& op = p.op[o]; double lf;
    if (op.modo == 0) {
      lf = base + std::log2((op.coarse == 0 ? 0.5 : op.coarse) * (1 + op.fine / 100.0));
      if (op.det != 7) lf += (op.det - 7) * 0.0209 * std::exp(-0.396 * (L440 + (v.nota - 69) / 12.0)) / 7;   // (c) fórmula do Dexed
    } else lf = std::log2(std::pow(10, op.coarse & 3) * std::pow(10, op.fine / 100.0));
    lf = jsRound(lf * 1024) / 1024;                        // passo de 1,17 cent (a)
    const double f = std::pow(2, lf) / FC * 16777216, m = std::pow(2, std::floor(std::log2(f)));
    v.inc[o] = (int) (int64_t) jsRound(jsRound(f / m * 4096) * m / 4096);                                   // mantissa de 12 bits (b)
    double lv = v.eg[(size_t) o].lvl;
    if (op.ams > 0) { double at = da * AMS_FAT[op.ams]; if (bias >= 0) at += AM_DB * AMS_FAT[op.ams] * (1 - bias); lv -= at / 6.0206 * 256; }
    lv = std::max(0.0, std::min(LVMAX, jsRound(lv))); v.lv[o] = (int) lv; v.att[o] = 4 * ((int) LVMAX - v.lv[o]);
  }
  if (!v.baixo && !v.sus) { bool mudo = true; for (int o = 0; o < 6; o++) if (al.car[o] && v.lv[o] > 60) mudo = false; if (mudo) v.ativa = false; }
}

// ---- núcleo: uma amostra a 49 096 Hz ----
double Motor::nucleo() {
  if (sub == 0) { blocoGlobal(); for (auto& v : vozes) if (v.ativa) blocoVoz(v); }
  if (++sub >= N) sub = 0;
  const auto& al = T.ALG[(size_t) p.alg]; const double fbk = p.fb > 0 ? FBK * std::ldexp(1.0, p.fb - 8) : 0, div = 8192 * COMP[al.ncar]; double soma = 0;
  for (auto& v : vozes) {
    if (!v.ativa) continue;
    int s = 0;
    for (int o = 5; o >= 0; o--) {
      int som = 0; for (int k = 0; k < al.nm[o]; k++) som += v.out[al.mods[o][k]];
      double pm = som * MODK;
      if (o == al.fbDst && fbk > 0) pm += (v.y1[al.fbSrc] + v.y2[al.fbSrc]) * fbk;
      const int f = v.ph[o] = (int) (((int64_t) v.ph[o] + v.inc[o]) & MASK), idx = (int) (((int64_t) f + (int64_t) pm) & MASK) >> 12, q = idx >> 10;
      const int a = T.LS[q & 1 ? 1023 - (idx & 1023) : idx & 1023] + v.att[o], ip = a >> 10; int z = ip >= 14 ? 0 : (T.EXPM[a & 1023] << 1) >> ip;
      if (q & 2) z = -z;
      v.y2[o] = v.y1[o]; v.y1[o] = v.out[o] = z; if (al.car[o]) s += z;
    }
    const double x = s / div, a = std::abs(x), k = a < 0.125 ? 16384 : a < 0.25 ? 8192 : a < 0.5 ? 4096 : 2048;   // conversor com expoente
    soma += jsRound(x * k) / k;
  }
  if (usaF1) soma = f1.passa(soma);
  return usaF2 ? f2.passa(soma) : soma;
}

void Motor::processa(float* L, float* R, int n) {
  for (int j = 0; j < n; j++) {
    volS += (g.vol - volS) * 0.002; rf += razao;
    while (rf >= 1) { rf -= 1; y[0] = y[1]; y[1] = y[2]; y[2] = y[3]; y[3] = nucleo(); }
    const double t = rf, a = y[0], b = y[1], c = y[2], d = y[3];       // reamostragem para a taxa do Live (Catmull-Rom)
    double s = (b + 0.5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)))) * G_SAIDA * volS;
    if (s > 0.7) s = 0.7 + 0.3 * std::tanh((s - 0.7) / 0.3); else if (s < -0.7) s = -0.7 - 0.3 * std::tanh((-s - 0.7) / 0.3);
    L[j] = R[j] = (float) s;
  }
}

}  // namespace dx
