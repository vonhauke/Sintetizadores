#include "Motor.h"

#include <algorithm>
#include <cmath>

namespace cz {

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr int FC = 40000;                // (b) taxa do núcleo: 4,48 MHz / 112
constexpr int NOTE_SHIFT = 9, PITCH_SHIFT = 20;   // (b)
constexpr double G_SAIDA = 4.0;          // (c) ganho de saída
constexpr double LPF_HZ = 18000;         // (c) o módulo de saída é um passa-baixas de 17 a 20 kHz (b)

struct Tabelas {
  int COS[2048], VOL[512];
  Tabelas() {
    for (int i = 0; i < 2048; i++) COS[i] = (int) std::floor(0xfff * (1 - std::cos(2 * PI * i / 0x7ff)) / 2);
    VOL[0] = 0; for (int i = 1; i < 512; i++) VOL[i] = (int) std::floor(std::pow(2 << 12, i / (double) 0x1ff));
  }
};
const Tabelas T;

// função de transferência e janela (b), código do chip: 0 serra, 1 quadrada, 2 pulso, 4 seno duplo, 5 serra-pulso, 6 ressonância
int fasePD(int w, int pos, int dcw) {
  const int pivot = 0x400 - dcw;
  switch (w) {
    case 0: return pos < pivot ? pos * 0x400 / pivot : 0x400 + (pos - pivot) * 0x400 / (0x800 - pivot);
    case 1: { const int q = pos & 0x3ff; return (q < pivot ? q * 0x400 / pivot : 0x3ff) | (pos & 0x400); }
    case 2: return pos < pivot * 2 ? pos * 0x800 / (pivot * 2) : 0x7ff;
    case 4: return pos < pivot ? pos * 0x800 / pivot : (pos - pivot) * 0x800 / (0x800 - pivot);
    case 5: return pos < 0x400 ? pos : pos < pivot + 0x400 ? 0x400 + (pos & 0x3ff) * 0x400 / pivot : 0x7ff;
    case 6: return (pos + ((pos * dcw) >> 6)) & 0x7ff;
    default: return 0;
  }
}
int janela(int win, int pos) {           // (b) 0 nenhuma, 1 serra descendente, 2 triângulo, 3 trapézio
  if (win == 1) return pos;
  if (win == 2) { int v = (pos & 0x3ff) * 2; if (pos < 0x400) v ^= 0x7fe; return v; }
  if (win == 3) return pos >= 0x400 ? (pos & 0x3ff) * 2 : 0;
  return 0;
}
int amostraPD(int w, int win, int pos, int dcw) {
  const int wn = janela(win, pos), s = T.COS[fasePD(w, pos, dcw)];
  return wn ? s * (0x800 - wn) / 0x800 : s;
}
constexpr int ONDA[9][2] = {{0, 0}, {0, 0}, {1, 0}, {2, 0}, {4, 0}, {5, 0}, {6, 1}, {6, 2}, {6, 3}};   // onda do painel (1 a 8) -> código do chip, janela

// tabelas de modulação (a: valores internos da especificação MIDI; as unidades físicas são (c))
constexpr int ANC_R[7][2] = {{0, 0x20}, {31, 0x400}, {47, 0x820}, {63, 0x1060}, {79, 0x20E0}, {95, 0x41E0}, {99, 0x53E0}};
constexpr int ANC_D[7][2] = {{0, 1}, {31, 32}, {47, 0x41}, {63, 0x83}, {79, 0x107}, {95, 0x20F}, {99, 0x300}};
constexpr int ANC_L[7][2] = {{0, 0}, {31, 31}, {47, 0x3F}, {63, 0x7F}, {79, 0xFF}, {95, 0x1FF}, {99, 0x27F}};
double interp(const int (&anc)[7][2], int a) {
  for (int i = 1; i < 7; i++) if (a <= anc[i][0]) { const double x0 = anc[i - 1][0], y0 = anc[i - 1][1], x1 = anc[i][0], y1 = anc[i][1]; return y0 + (y1 - y0) * (a - x0) / (x1 - x0); }
  return anc[6][1];
}
double vibHz(int a) { return 0.05 * interp(ANC_R, a) / 32; }                 // (c)
double vibCents(int a) { return a <= 0 ? 0 : 150 * interp(ANC_D, a) / 768; } // (c)
double vibAtraso(int a) { return 0.005 * interp(ANC_L, a); }                 // (c)
double portSeg(int a) { return a <= 0 ? 0 : 0.02 * std::pow(150, a / 99.0); }   // (c) 0,02 s a 3 s, tempo constante
double mixGanho(int n) { return std::pow(10, -3.0 * (9 - n) / 20); }         // (c) 3 dB por passo
double keyT(int n) { return std::max(0.0, std::min(1.0, (n - 36) / 48.0)); } // posição da tecla no teclado de 49 notas
constexpr int KF_W[10] = {0x00, 0x1F, 0x2C, 0x39, 0x46, 0x53, 0x60, 0x6E, 0x92, 0xFF}, KF_A[10] = {0x00, 0x08, 0x11, 0x1A, 0x24, 0x2F, 0x3A, 0x45, 0x52, 0x5F};
double jsRound(double x) { return std::floor(x + 0.5); }

Tom normal(Tom t) {                      // combinações que o aparelho não aceita
  for (auto& l : t.l) { if (l.w0 >= 6 && l.w1 >= 6) l.w1 = 0; for (auto* e : {&l.dco, &l.dcw, &l.dca}) if (e->sus > e->fim) e->sus = 0; }   // (a) as ressonantes não se combinam entre si
  if (t.lineSel < 2) t.ring = t.noise = 0;                 // (a) só valem com duas linhas
  if (t.ring && t.noise) t.noise = 0;                      // (a) excludentes
  return t;
}
}  // namespace

Tom inicial() {
  Tom t{}; t.detS = 1; t.vibW = 1;
  for (auto& l : t.l) {
    l.w0 = 1; for (auto* e : {&l.dco, &l.dcw, &l.dca}) { for (int& r : e->r) r = 50; e->sus = 1; e->fim = 2; e->r[0] = e->l[0] = 99; }
    l.dco.r[0] = 50; l.dco.l[0] = 0; l.dco.sus = 0; l.dco.fim = 1;
  }
  return t;
}

// envelopes de 8 passos: conversões do painel para o valor interno (a) e contador do chip (b)
void Motor::Env::inicia(const Envelope& d, int soma) { def = d; add = soma; cur = 0; i = 0; done = wait = rel = false; passo(); }
void Motor::Env::passo() {
  const int a = def.r[i], b = def.l[i]; int rb, alvo;
  if (tipo == DCO) { rb = a * 127 / 99; const int v = b <= 63 ? b : b + 4; alvo = ((v & 63) << 16) * (v & 64 ? 32 : 1); }   // 6,25 cents por unidade, ou 2 semitons com o bit 6
  else if (tipo == DCW) { rb = a * 119 / 99 + 8; alvo = (b * 127 / 99) << 19; }
  else { rb = a * 119 / 99 + add; alvo = (b == 0 ? 0 : b + 28) << 18; }        // (c) key follow do DCA: passos de 8 dobram a velocidade
  rb = std::min(127, rb);
  rate = (8 | (rb & 7)) << (rb >> 3);                      // (b) mantissa de 3 bits e expoente: a velocidade dobra a cada 8
  tgt = i == def.fim - 1 ? 0 : alvo;                       // (a) o nível do END é forçado a 0
  dir = tgt < cur;
}
void Motor::Env::solta() { rel = true; if (wait) { wait = false; avanca(); } }
void Motor::Env::avanca() { if (i >= def.fim - 1) { done = true; return; } i++; passo(); }
void Motor::Env::tick() {
  if (done) return;
  if (cur != tgt) {
    if (!dir) cur = tgt - cur <= rate ? tgt : cur + rate;
    else cur = cur - tgt <= rate ? tgt : cur - rate;
  }
  if (cur == tgt && !wait) {
    if (i == def.fim - 1) { done = true; return; }
    if (i == def.sus - 1 && !rel) { wait = true; return; }
    avanca();
  }
}

Motor::Motor(double taxa) : tabela(65536) {
  for (int q = 1; q < 65536; q++) tabela[(size_t) q] = jsRound(std::pow(2, PITCH_SHIFT) * 440 * std::pow(2, (q / 512.0 - 69) / 12) * 2048 / FC);   // (c) Lá4 = 440 Hz (o chip usa 442)
  for (auto& v : vozes) { v.dco.tipo = DCO; v.dcw.tipo = DCW; v.dca.tipo = DCA; }
  prepara(taxa);
}
void Motor::prepara(double fs) {
  panico(); cnt = 0; sem = 20211115; rf = 0; razao = FC / fs; y.fill(0); z1 = z2 = 0; sust = false;
  const double fc = std::min(LPF_HZ, 0.45 * fs), w0 = 2 * PI * fc / fs, al = std::sin(w0) / (2 * 0.7071067811865476), c = std::cos(w0), a0 = 1 + al;
  b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
}
void Motor::panico() { for (auto& v : vozes) v.act = false; nn = np = 0; }

int Motor::livres() const { int q = 0; for (auto& v : vozes) q += !v.act; return q; }
void Motor::mata(int k) {                                  // corta a nota k e a tira da lista
  for (int j = 0; j < notas[(size_t) k].nv; j++) vozes[(size_t) notas[(size_t) k].voz[(size_t) j]].act = false;
  for (int j = k; j + 1 < nn; j++) notas[(size_t) j] = notas[(size_t) j + 1];
  nn--;
}

// alocação (a): 8 vozes com uma linha, 4 com duas; sem voz livre, rouba a mais antiga
void Motor::notaOn(int n, int) {
  if (n < 0 || n > 127) return;
  if (p.solo || p.mix) {
    const bool legato = np > 0 && nn > 0;
    if (np < (int) pilha.size()) pilha[(size_t) np++] = n;
    if (legato && p.portOn) { desliza(notas[0], n); return; }
    while (nn) mata(nn - 1);
  }
  const Tom ta = normal(tom), tb = normal(tom2);
  struct Espec { const Tom* t; int linha; double gain; bool b; }; std::array<Espec, 4> es; int ne = 0;
  const auto junta = [&](const Tom& t, double g) {
    es[(size_t) ne++] = {&t, t.lineSel == 1 ? 1 : 0, g, false};
    if (t.lineSel >= 2) es[(size_t) ne++] = {&t, t.lineSel == 2 ? 0 : 1, g, true};
  };
  junta(ta, 1); if (p.mix) junta(tb, mixGanho(p.mixLevel));
  while (livres() < ne && nn) mata(0);
  Nota x; x.n = n; x.held = true; x.vibW = ta.vibW; x.vibD = ta.vibD; x.vibR = ta.vibR; x.vibP = ta.vibP;
  int ant = -1;
  for (int k = 0, j = 0; k < ne; k++, j++) {
    while (vozes[(size_t) j].act) j++;
    const auto& e = es[(size_t) k]; const auto& l = e.t->l[e.linha]; auto& v = vozes[(size_t) j];
    v.act = true; v.pos = v.step = 0; v.lim = 1024; v.pm = v.pctl = v.last = 0; v.pLast = -1;   // (b) o CZ-101 zera a fase ao iniciar a nota
    const int *o0 = ONDA[l.w0], *o1 = l.w1 ? ONDA[l.w1] : o0;
    v.w0 = o0[0]; v.w1 = o1[0]; v.win = o0[1] ? o0[1] : o1[1];   // (b) a janela vale para a voz inteira
    v.gain = e.gain; v.det = e.b ? (e.t->detS ? 1 : -1) * (e.t->detO * 1200 + e.t->detN * 100 + e.t->detF * 98.4375 / 60) : 0; v.oct = e.t->oct;   // (a) FINE 60 ~ 63/64 de semitom (c)
    v.dco.inicia(l.dco, 0); v.dcw.inicia(l.dcw, 0); v.dca.inicia(l.dca, (int) jsRound(KF_A[l.kfA] / 95.0 * keyT(n) * 16));   // (c) até +16 no byte de rate
    v.kfw = 1 - KF_W[l.kfW] / 255.0 * keyT(n);             // (c)
    v.ring = e.b && e.t->ring; v.noiz = e.b && e.t->noise; v.par = e.b ? ant : -1;
    ant = j; x.voz[(size_t) x.nv++] = j;
  }
  notas[(size_t) nn++] = x; pitchCtl(notas[(size_t) nn - 1]);
}
void Motor::desliza(Nota& i, int n) {
  const double t = portSeg(p.portTime); const int de = i.n; i.n = n;
  if (t <= 0) return;
  i.port += (de - n) * 100; i.portRate = std::abs(i.port) / (t * FC / 8);      // (c) deslize linear em cents, tempo constante
}
void Motor::notaOff(int n) {
  if (p.solo || p.mix) {
    int k = np - 1; while (k >= 0 && pilha[(size_t) k] != n) k--;
    if (k < 0) return;
    for (np--; k < np; k++) pilha[(size_t) k] = pilha[(size_t) k + 1];
    if (!nn) return;
    auto& i = notas[0];
    if (np) desliza(i, pilha[(size_t) np - 1]); else if (sust) i.pend = true; else solta(i);
    return;
  }
  for (int k = 0; k < nn; k++) if (auto& i = notas[(size_t) k]; i.n == n && i.held) { i.held = false; if (sust) i.pend = true; else solta(i); return; }
}
void Motor::solta(Nota& i) { for (int j = 0; j < i.nv; j++) { auto& v = vozes[(size_t) i.voz[(size_t) j]]; v.dco.solta(); v.dcw.solta(); v.dca.solta(); } }
void Motor::pedal(bool v) { sust = v; if (!v) for (int k = 0; k < nn; k++) if (auto& i = notas[(size_t) k]; i.pend) { i.pend = false; solta(i); } }

// controle a cada 8 amostras do núcleo: vibrato, deslize, pitch base
void Motor::pitchCtl(Nota& i) {
  i.vib = 0;
  if (p.vibOn && i.vibD > 0) {
    const double tt = i.lfoT / FC, dl = vibAtraso(i.vibP);
    if (tt >= dl) {
      i.lfoPh += vibHz(i.vibR) * 8 / FC; if (i.lfoPh >= 1) i.lfoPh -= 1;
      const double ph = i.lfoPh, x = i.vibW == 1 ? (ph < 0.5 ? -1 + 4 * ph : 3 - 4 * ph) : i.vibW == 2 ? 2 * ph - 1 : i.vibW == 3 ? 1 - 2 * ph : (ph < 0.5 ? 1 : -1);
      i.vib = x * vibCents(i.vibD) * std::min(1.0, (tt - dl) / 0.05);
    }
  }
  i.lfoT += 8;
  if (std::abs(i.port) > 0) i.port = std::abs(i.port) <= i.portRate ? 0 : i.port - (i.port > 0 ? i.portRate : -i.portRate);
  const double ex = p.master + p.bend * p.bendRange * 100 + i.vib + i.port;
  for (int j = 0; j < i.nv; j++) { auto& v = vozes[(size_t) i.voz[(size_t) j]]; v.pctl = (int) jsRound((i.n + p.transp + 12 * v.oct) * 512 + (v.det + ex) * 512 / 100); }
}

// uma amostra do núcleo (40 kHz), soma das vozes em inteiros de 16 bits (b)
double Motor::nucleo() {
  const bool ctl = (cnt++ & 7) == 0; double soma = 0;
  for (int k = nn - 1; k >= 0; k--) {
    auto& i = notas[(size_t) k]; if (ctl) pitchCtl(i);
    bool vivo = false;
    for (int j = 0; j < i.nv; j++) {
      auto& v = vozes[(size_t) i.voz[(size_t) j]];
      if (!v.act) continue;
      vivo = true;
      if (ctl && v.noiz) v.pm = rnd() & 1 ? 32 << NOTE_SHIFT : 0;                // (b) a afinação salta 32 semitons acima, sorteio a cada 8 amostras
      const int q = v.pctl + (v.dco.cur >> 11) + v.pm;
      if (q != v.pLast) { v.pLast = q; v.step = q > 0 && q < 65536 ? (uint32_t) (uint64_t) tabela[(size_t) q] : 0; v.lim = 1024 - std::min(1024, (int) (v.step >> (PITCH_SHIFT - 2))); }
      const int pos = (v.pos >> PITCH_SHIFT) & 0x7ff, w = v.pos >> 31 ? v.w1 : v.w0;
      const int dcw = std::min((int) std::floor((v.dcw.cur >> 16) * v.kfw), v.lim);
      int s = amostraPD(w, v.win, pos, dcw);
      const int vol = T.VOL[v.dca.cur >> 16];
      s = ((s * vol) >> 12) - (vol >> 1);
      if (v.ring && v.par >= 0) s = (int) ((int64_t) s * vozes[(size_t) v.par].last / 0x1000);   // (b) anel: produto com a amostra da linha 1
      v.last = s; soma += s * v.gain;
      v.dca.tick(); v.dcw.tick(); v.dco.tick();
      v.pos += v.step;
      if (v.dca.done) v.act = false;
    }
    if (!vivo) { for (int j = k; j + 1 < nn; j++) notas[(size_t) j] = notas[(size_t) j + 1]; nn--; }
  }
  return (soma > 32767 ? 32767 : soma < -32768 ? -32768 : std::trunc(soma)) / 32768;
}

void Motor::processa(float* L, float* R, int n) {
  const double gv = p.vol * p.vol * G_SAIDA;
  for (int j = 0; j < n; j++) {
    rf += razao;
    while (rf >= 1) { rf -= 1; y[0] = y[1]; y[1] = y[2]; y[2] = y[3]; y[3] = nucleo(); }
    const double t = rf, a = y[0], b = y[1], c = y[2], d = y[3];       // (c) reamostragem 40 kHz -> taxa do Live: interpolação cúbica de Catmull-Rom
    const double x = b + 0.5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
    const double o = b0 * x + z1; z1 = b1 * x - a1 * o + z2; z2 = b2 * x - a2 * o;
    double s = o * gv; if (s > 0.7) s = 0.7 + 0.3 * std::tanh((s - 0.7) / 0.3); else if (s < -0.7) s = -0.7 - 0.3 * std::tanh((-s - 0.7) / 0.3);
    L[j] = R[j] = (float) s;
  }
}

}  // namespace cz
