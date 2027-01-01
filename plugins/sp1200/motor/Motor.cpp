#include "Motor.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace sp {

namespace {
constexpr double PI = 3.14159265358979323846, FA = 1e9 / 38402, FUNDO = 2048;        // (a) período de 9602h ns = 26.040,3 Hz; 12 bits
constexpr double PICO = 12000, BASE = 700, TAU = 0.15, RES = 0.6, FIXO_A = 5000, FIXO_B = 9000, GANHO_MIX = 0.45;   // (c) todos
double jsRound(double x) { return std::floor(x + 0.5); }
double razao(double v) { return std::pow(2, (v - 16) / 12); }                         // (c) um semitom por passo
double decaySeg(double d) { return 0.03 * std::pow(2.6 / 0.03, d / 31); }             // (c)
double bh(double u) { const double a = PI * u; return 0.35875 + 0.48829 * std::cos(a) + 0.14128 * std::cos(2 * a) + 0.01168 * std::cos(3 * a); }
int comSwing(int t, int s) { const int q = t / 24 * 24, r = t - q; return q + (r < 12 ? (int) jsRound(r * s / 12.0) : s + (int) jsRound((r - 12) * (24 - s) / 12.0)); }   // (c)
}  // namespace

Seg fazSeg(int compassos, int num, int den, int swing, std::vector<Ev> evs) {
  Seg s; s.tpc = num * 96 / den; s.total = compassos * s.tpc; s.swing = swing;
  const auto q = [&](const Ev& e) { return comSwing(e.t, s.swing) % s.total; };
  std::stable_sort(evs.begin(), evs.end(), [&](const Ev& a, const Ev& b) { return q(a) < q(b); });
  s.evs = std::move(evs); for (auto& e : s.evs) s.quando.push_back(q(e));
  return s;
}

Motor::Motor(double taxa) { for (int i = 0; i < NS; i++) par[(size_t) i].canal = i % 8; prepara(taxa); }
void Motor::prepara(double taxa) {
  fs = taxa; fso = 2 * fs; rel = 0; bp = 0; buf.fill(0); ca = 0; soltaPads(); np = ns = 0; rel24 = {}; livre = 0; nLivre = 0;
  const auto bq = [&](double fc, double* o) { const double w = 2 * PI * fc / fso, al = std::sin(w) / (2 * std::sqrt(0.5)), c = std::cos(w), a0 = 1 + al; o[0] = (1 - c) / 2 / a0; o[1] = (1 - c) / a0; o[2] = (1 - c) / 2 / a0; o[3] = -2 * c / a0; o[4] = (1 - al) / a0; };
  bq(FIXO_A, bqA); bq(FIXO_B, bqB);
  for (int i = 0; i < 8; i++) { auto& c = can[(size_t) i]; c = {}; c.tipo = i < 2 ? 1 : i < 6 ? 2 : 0; c.bq = i < 4 ? bqA : bqB; }
  kFe = std::exp(-1 / (TAU * FA)); passo = FA / fso;
  // decimador 2:1: sinc janelada de 95 pontos
  double soma = 0; for (int i = 0; i < 95; i++) { const double t = i - 47.0, z = PI * t / 2; h[(size_t) i] = (float) ((i == 47 ? 1 : std::sin(z) / z) * bh(t / 48)); soma += h[(size_t) i]; }
  for (auto& x : h) x = (float) (x / soma);
}
void Motor::poeBanco(const Banco* b) {
  for (auto& c : can) if (c.som >= 0) { const auto& s = b->som[(size_t) c.som]; if (!s || s->data() != c.d) c.som = -1; }
  banco = b;
}

void Motor::toca(int i, int vel, int tune, bool gravaNota) {
  if (i < 0 || i >= NS) return;
  if (gravaNota && rec && rel24.rodando()) { int p, r; const double x = rel24.onde(); const auto t = (int64_t) std::floor(x); if (acha(t, p, r)) grava(i, vel, tune, r + std::min(0.999, x - (double) t)); }
  if (!banco || !banco->som[(size_t) i]) return;
  const auto& d = *banco->som[(size_t) i]; const auto& s = par[(size_t) i]; const int n = (int) d.size();
  int ini = prog ? prog->corte[(size_t) i][0] : 0, fim = prog ? prog->corte[(size_t) i][1] : 0;
  if (fim <= 0 || fim > n) fim = n;
  if (ini < 0 || ini >= fim) ini = 0;
  if (fim <= ini) return;
  size_t k = (size_t) (s.canal & 7);
  if (aloc && can[k].som >= 0 && can[k].som != i && can[k ^ 1].som < 0) k ^= 1;       // (a) Dynamic Allocation: canal parceiro
  auto& c = can[k]; c.som = i; c.d = d.data(); c.pos = ini; c.fim = fim;
  c.inc = razao(tune >= 0 ? tune : s.modo == 0 ? s.val : 16);
  c.niv = jsRound(255 * (s.nivel / 31.0) * (vel / 31.0));                             // (b) volume em 8 bits
  c.env = 255; c.dEnv = s.modo == 1 ? 255 / (decaySeg(s.val) * FA) : 0; c.fe = 1;
}
void Motor::repete(int i, int vel, int tune, bool on) {
  int k = 0; for (int j = 0; j < nr; j++) if (reps[(size_t) j].som != i || reps[(size_t) j].tune != tune) reps[(size_t) k++] = reps[(size_t) j];
  nr = k; if (on && nr < 16) reps[(size_t) nr++] = {i, vel, tune};
}
void Motor::apaga(int i, bool on) { int k = 0; for (int j = 0; j < na; j++) if (apg[(size_t) j] != i) apg[(size_t) k++] = apg[(size_t) j]; na = k; if (on && na < 16) apg[(size_t) na++] = i; }

bool Motor::acha(int64_t t, int& p, int& r) const {
  if (!prog || prog->ordem.empty() || t < 0) return false;
  if (!prog->song) { p = prog->ordem[0]; r = (int) (t % prog->segs[(size_t) p].total); return true; }
  for (size_t i = 0; i < prog->ordem.size(); i++) { const int q = prog->segs[(size_t) prog->ordem[i]].total; if (t < q) { p = prog->ordem[i]; r = (int) t; return true; } t -= q; }
  return false;                                            // a song acabou
}
// A nota gravada vai para o painel, que a põe no segmento e devolve o programa novo. Aqui só se marca para não tocá-la de novo nesta passada.
void Motor::grava(int i, int vel, int tune, double tp) {
  if (!prog || prog->song || ns >= (int) saida.size()) return;
  const int q = (int) std::fmod(jsRound(tp / ac) * ac, prog->segs[(size_t) prog->ordem[0]].total);
  saida[(size_t) ns++] = {0, q, i, vel, tune};
  if (np == (int) pula.size()) { std::copy(pula.begin() + 1, pula.end(), pula.begin()); np--; }
  pula[(size_t) np++] = {i, tune, q, (int64_t) std::floor(rel24.onde())};
}
void Motor::avanca(int64_t abs) {
  int p, t; if (!acha(abs, p, t)) return;
  onde = p; tick = t; const auto& s = prog->segs[(size_t) p];
  for (auto i = std::lower_bound(s.quando.begin(), s.quando.end(), t) - s.quando.begin(); i < (long) s.quando.size() && s.quando[(size_t) i] == t; i++) {
    const auto& e = s.evs[(size_t) i]; bool nao = false;
    if (rec) for (int j = 0; j < na; j++) if (apg[(size_t) j] == e.som) { nao = true; if (ns < (int) saida.size()) saida[(size_t) ns++] = {1, e.t, e.som, 0, e.tune}; break; }
    for (int j = 0; j < np; j++) if (const auto& x = pula[(size_t) j]; x.som == e.som && x.tune == e.tune && x.t == e.t) { if (abs - x.em <= ac) nao = true; pula[(size_t) j] = pula[(size_t) --np]; break; }
    if (!nao) toca(e.som, e.vel, e.tune);
  }
  if (metro && rec && t % metro == 0) clique(t % s.tpc == 0);
  if (nr && t % ac == 0) for (int j = 0; j < nr; j++) { const auto r = reps[(size_t) j]; toca(r.som, r.vel, r.tune); if (rec) grava(r.som, r.vel, r.tune, t); }
}

void Motor::processa(float* L, float* R, int n) {
  const double gm = GANHO_MIX * mixVol;
  for (int j = 0; j < n; j++) {
    if (int64_t t; rel24.rodando()) { if (rel24.bate(t)) avanca(t); }
    else if (nr) { livre += pulsoLivre; if (livre >= 1) { livre -= 1; if (++nLivre % ac == 0) for (int k = 0; k < nr; k++) toca(reps[(size_t) k].som, reps[(size_t) k].vel, reps[(size_t) k].tune); } }
    for (int o = 0; o < 2; o++) {
      rel += passo; double a = 0, mix = 0; const bool bate = rel >= 1;
      if (bate) { rel -= 1; a = rel / passo; }
      for (int k = 0; k < 8; k++) {
        auto& c = can[(size_t) k]; double x;
        if (bate) {
          c.ant = c.novo;
          if (c.som >= 0) {
            const int i = (int) c.pos;                     // leitura por índice truncado, sem interpolação
            if (i >= c.fim) { c.som = -1; c.novo = 0; }
            else {
              const double g8 = jsRound(c.niv * (int) c.env / 255);                   // ganho de 8 bits (nível × decay)
              c.novo = c.d[i] * g8 / (FUNDO * 255); c.pos += c.inc;
              if (c.dEnv != 0) { c.env -= c.dEnv; if (c.env <= 0) { c.env = 0; c.som = -1; } }
            }
          } else c.novo = 0;
          if (c.tipo == 1) { c.fe *= kFe; c.g = std::tan(PI * std::min(0.45, (BASE + (PICO - BASE) * c.fe) / fso)); }
          x = c.ant * (1 - a) + c.novo * a;                // média exata do degrau dentro deste período
        } else x = c.novo;
        if (!cru) {
          auto& s = c.s;
          if (c.tipo == 1) {                               // (a) canais 1–2: passa-baixas de 4 polos com corte que cai
            if (c.g == 0) c.g = std::tan(PI * BASE / fso);
            const double G = c.g / (1 + c.g), G2 = G * G, kr = RES, Z = (1 - G) * (G2 * G * s[0] + G2 * s[1] + G * s[2] + s[3]);
            double u = (x * (1 + kr) - kr * Z) / (1 + kr * G2 * G2);
            for (auto& q : s) { const double v = (u - q) * G, y = v + q; q = y + v; u = y; }
            x = u;
          } else if (c.tipo == 2) {                        // (a) canais 3–6: passa-baixas fixo
            const double* q = c.bq; const double y = q[0] * x + s[0]; s[0] = q[1] * x - q[3] * y + s[1]; s[1] = q[2] * x - q[4] * y; x = y;
          }                                                // (a) canais 7–8: sem filtro
        }
        if (solo < 0 || solo == k) mix += x;
      }
      buf[(size_t) bp] = (float) mix; bp = (bp + 1) & 127;
    }
    double y = 0; const int p = bp - 1; for (int i = 0; i < 95; i++) y += (double) h[(size_t) i] * (double) buf[(size_t) ((p - i) & 127)];
    y *= gm;
    if (ca > 0.001) { cph += cf / fs; y += 0.25 * metVol * mixVol * ca * std::sin(2 * PI * cph); ca *= 1 - 220 / fs; }
    if (y > 0.7) y = 0.7 + 0.28 * std::tanh((y - 0.7) / 0.28); else if (y < -0.7) y = -0.7 - 0.28 * std::tanh((-y - 0.7) / 0.28);   // (c) limitador suave
    L[j] = R[j] = (float) y;
  }
}

}  // namespace sp
