#include "Motor.h"

#include <cstring>

namespace bt {

static constexpr double METAL[6] = {205.3, 304.4, 369.6, 522.7, 540, 800};
// curvas prontas: a saturação de 1 a 100 % e os degraus de 4 a 15 bits
struct Curvas {
  std::vector<nos::Curva> satura, degrau;
  Curvas() {
    for (int i = 1; i <= 100; i++) { const double k = 1 + i / 100.0 * 8; satura.emplace_back([k](double x) { return std::tanh(k * x) / std::tanh(k); }, 1024); }
    for (int b = 4; b < 16; b++) { const double m = std::exp2(b - 1); degrau.emplace_back([m](double x) { return std::clamp(std::floor(x * m + 0.5) / m, -1.0, 1.0); }, 16384); }
  }
};
static const Curvas& curvas() { static const Curvas c; return c; }

int somDaNota(int maq, int nota) {
  const char* id = nullptr;
  switch (nota) {
    case 35: id = "b2"; break; case 36: id = "bd"; break; case 37: id = "rs"; break; case 38: id = "sd"; break; case 39: id = "cp"; break; case 40: id = "s2"; break;
    case 41: case 43: case 45: id = "lt"; break; case 47: id = "mt"; break; case 48: case 50: id = "ht"; break; case 42: case 44: id = "ch"; break; case 46: id = "oh"; break;
    case 49: case 57: id = "cr"; break; case 51: case 59: id = "rd"; break; case 54: id = "tb"; break; case 56: id = "cb"; break; default: return -1;
  }
  const auto& m = MAQUINAS[(size_t) maq]; const auto acha = [&](const char* x) { for (int i = 0; i < m.n; i++) if (!std::strcmp(m.s[(size_t) i].id, x)) return i; return -1; };
  const int i = acha(id); if (i >= 0) return i;
  // quem só tem um bumbo, uma caixa ou um prato usa esse
  return !std::strcmp(id, "b2") ? acha("bd") : !std::strcmp(id, "s2") ? acha("sd") : !std::strcmp(id, "cr") || !std::strcmp(id, "rd") ? acha("cy") : -1;
}

Motor::Motor(double taxa) {
  for (size_t m = 0; m < NM; m++) { ouve[m] = 0x7fff; for (size_t i = 0; i < NS; i++) {
    val[m][i].fill(0); val[m][i][BITS] = 16; passos[m][i] = 0; if ((int) i >= MAQUINAS[m].n) continue;
    const auto& s = MAQUINAS[m].s[i]; passos[m][i] = s.batida; for (int k = 0; k < s.n; k++) val[m][i][(size_t) s.p[(size_t) k].c] = s.p[(size_t) k].val; } }
  curvas(); prepara(taxa);
}
void Motor::prepara(double taxa) {
  fs = taxa; quadrada.prepara(fs, nos::coefQuadrada); triangular.prepara(fs, nos::coefTriangular); lim.prepara(fs); atraso = {};
  ruido.resize((size_t) fs); nos::Ruido r; for (auto& x : ruido) x = (float) r.anda();
  for (auto& v : vozes) v.viva = false;
  aberto = nullptr; aceso.fill(0); par = {}; impar = {};
}
void Motor::panico() { for (auto& v : vozes) if (v.viva) v.corta.vai(0, 0.004, fs); aberto = nullptr; }

void Motor::toca(int i, double forca) {
  if (i < 0 || i >= MAQUINAS[(size_t) maquina].n || !(ouve[(size_t) maquina] >> i & 1)) return;
  const Som& s = MAQUINAS[(size_t) maquina].s[(size_t) i]; const auto& p = val[(size_t) maquina][(size_t) i];
  if (!std::strcmp(s.id, "ch") && aberto) { aberto->corta.vai(0, 0.004, fs); aberto = nullptr; }   // o hat fechado corta o aberto
  Voz* v = &vozes[0]; for (auto& x : vozes) { if (!x.viva) { v = &x; break; } if (x.ordem < v->ordem) v = &x; }
  if (v == aberto) aberto = nullptr;
  v->viva = true; v->som = i; v->ordem = ++conta; v->n = 0; v->s = &s; v->fase.fill(0); v->corta.pula(1); v->clique = false; for (auto& f : v->f) f.zera(); for (auto& e : v->env) e.comeca(fs);
  if (!std::strcmp(s.id, "oh")) aberto = v;
  const int bits = (int) std::lround(p[BITS]); v->degrau = bits < 16 ? &curvas().degrau[(size_t) std::clamp(bits - 4, 0, 11)] : nullptr; v->satura = nullptr;
  const double nivel = s.ajuste * p[LEVEL] * p[LEVEL] / 4900 * forca;
  const auto ms = [&](Controle c) { return p[(size_t) c] / 1000; };
  const auto para = [&](size_t k, double seg) { v->para[k] = (int64_t) std::ceil(seg * fs - 1e-6); };
  const auto env = [&](size_t k, double decay, double pico) { v->env[k].sobe(pico); v->env[k].cai(0.001, pico, 0, decay / 6.9); };
  v->para.fill(0);
  switch (s.tipo) {
    case Kick: {
      v->ganho = 0.7 * nivel; v->hz[0].pula(p[START]); v->hz[0].vai(p[END], ms(SWEEP) / 3, fs); env(0, ms(DECAY), 1); para(0, ms(DECAY) * 1.1 + 0.05);
      const int d = (int) std::lround(p[DRIVE]); if (d > 0) { v->satura = &curvas().satura[(size_t) std::min(d, 100) - 1]; v->sat = {}; }
      if ((v->clique = p[CLICK] > 0)) { v->f[0].passaAlta(s.o[0], 1, fs); v->env[1].cai(0, p[CLICK] / 100 * s.o[1], 0, s.o[2]); para(1, 0.05); }
    } break;
    case Snare:
      v->ganho = 0.6 * nivel;
      for (size_t k = 0; k < 2; k++) { const double f = p[TUNE] * (k ? 330.0 / 180 : 1); v->hz[k].pula(f * s.o[1]); v->hz[k].vai(f, s.o[2], fs); }
      env(0, ms(BODYDECAY), p[BODY] / 100 * 0.6); para(0, ms(BODYDECAY) * 1.1 + 0.05);
      v->f[0].passaAlta(p[NOISEFREQ], 1, fs); env(1, ms(NOISEDECAY), p[SNAPPY] / 100 * 0.8); para(1, std::min(0.95, ms(NOISEDECAY) * 1.1 + 0.05)); break;
    case Tom:
      v->ganho = 0.8 * nivel; v->hz[0].pula(p[TUNE] * (1 + p[DROP] / 100)); v->hz[0].vai(p[TUNE], s.o[0], fs); env(0, ms(DECAY), 1); para(0, ms(DECAY) * 1.1 + 0.05);
      if ((v->clique = p[ATTACK] > 0)) { v->f[0].passaAlta(1500, 1, fs); v->env[1].cai(0, p[ATTACK] / 100 * 0.5, 0, 0.003); para(1, 0.05); }
      break;
    case Rim:
      v->ganho = 0.7 * nivel; v->ponto[0] = triangular.afina(p[TUNE]); v->ponto[1] = quadrada.afina(p[TUNE] * 3.5); env(0, ms(DECAY), 0.8); env(1, ms(DECAY) * 0.6, 0.25); para(0, ms(DECAY) * 1.1 + 0.05);
      v->f[0].passaAlta(3000, 1, fs); v->f[1].passaAlta(300, 1, fs); v->env[2].cai(0, 0.5, 0, 0.003); para(1, 0.05); break;
    case Clap:
      v->ganho = 0.9 * nivel; v->f[0].passaFaixa(p[TONE], s.o[0], fs); for (int k = 0; k < 3; k++) v->env[0].cai(k * s.o[1], 1, 0, 0.003);
      v->env[0].cai(3 * s.o[1], 1, 0, ms(TAIL) / 6.9); para(1, 3 * s.o[1] + std::min(0.9, ms(TAIL) * 1.1 + 0.05)); break;
    case Tamb:
      v->ganho = 0.9 * nivel; v->f[0].passaFaixa(p[TONE], 0.9, fs); v->env[0].sobe(0.8); v->env[0].cai(0.001, 0.8, 0.2, 0.006); v->env[0].cai(0.022, 1, 0, ms(DECAY) / 6.9); para(1, 0.022 + std::min(0.9, ms(DECAY) * 1.1 + 0.05)); break;
    case Cowbell:
      v->ganho = 0.9 * nivel; v->ponto[0] = quadrada.afina(p[TUNE]); v->ponto[1] = quadrada.afina(p[TUNE] * (800.0 / 540)); v->f[0].passaFaixa(2640, 0.8, fs);
      v->env[0].sobe(1); v->env[0].cai(0.001, 1, 0.25, 0.012); v->env[0].cai(0.05, -1, 0, ms(DECAY) / 6.9); para(0, ms(DECAY) * 1.1 + 0.1); break;
    case Hat: case Cymbal:
      v->ganho = (s.tipo == Hat ? 2.5 : 2.2) * nivel; for (size_t k = 0; k < 6; k++) v->ponto[k] = quadrada.afina(METAL[k] * p[TUNE] / 100);
      v->f[0].passaFaixa(s.o[0], 0.8, fs); v->f[1].passaAlta(p[BRIGHT], 1, fs); v->f[2].passaAlta(p[BRIGHT], 1, fs); env(0, ms(DECAY), 1); para(0, ms(DECAY) * 1.1 + 0.05); break;
  }
  v->fim = std::max(v->para[0], v->para[1]) + (int64_t) (0.01 * fs); aceso[(size_t) i] = (int) (0.08 * fs);
}

void Motor::rendeVoz(Voz& v, double* x, int q) {
  const auto seno = [](double& f, double hz, double T) { const double y = std::sin(2 * nos::PI * f); f += hz * T; f -= std::floor(f); return y; }; const double T = 1 / fs;
  for (int i = 0; i < q; i++) {
    const bool osc = v.n < v.para[0], chia = v.n < v.para[1]; const double r = chia ? ruido[(size_t) v.n] : 0; double y = 0;
    switch (v.s->tipo) {
      case Kick: case Tom:
        y = osc ? seno(v.fase[0], v.hz[0].anda(), T) : 0; if (v.satura) y = v.sat.passa(y, *v.satura);
        y *= v.env[0].anda(); if (v.clique) y += v.f[0].passa(r) * v.env[1].anda();
        break;
      case Snare:
        if (osc) for (size_t k = 0; k < 2; k++) { const double f = v.hz[k].anda(); y += v.s->o[0] > 0 ? triangular.le(v.fase[k], f) : seno(v.fase[k], f, T); }
        y = y * v.env[0].anda() + v.f[0].passa(r) * v.env[1].anda(); break;
      case Rim:
        if (osc) y = triangular.le(v.fase[0], v.ponto[0]) * v.env[0].anda() + quadrada.le(v.fase[1], v.ponto[1]) * v.env[1].anda();
        y = v.f[1].passa(y + v.f[0].passa(r) * v.env[2].anda()); break;
      case Clap: case Tamb: y = v.f[0].passa(r) * v.env[0].anda(); break;
      case Cowbell: if (osc) y = 0.5 * (quadrada.le(v.fase[0], v.ponto[0]) + quadrada.le(v.fase[1], v.ponto[1])); y = v.f[0].passa(y) * v.env[0].anda(); break;
      case Hat: case Cymbal:
        if (osc) for (size_t k = 0; k < 6; k++) y += quadrada.le(v.fase[k], v.ponto[k]);
        y = v.f[2].passa(v.f[1].passa(v.f[0].passa(y / 6))) * v.env[0].anda(); break;
    }
    y *= v.ganho * v.corta.anda(); x[i] += v.degrau ? (*v.degrau)(y) : y;
    if (++v.n >= v.fim || (v.corta.valor() < 1e-5)) { v.viva = false; if (aberto == &v) aberto = nullptr; return; }
  }
}
void Motor::rende(double* x, int n) { for (auto& v : vozes) if (v.viva) rendeVoz(v, x, n); }

// Os passos pares e os ímpares têm um relógio cada: o swing atrasa só os ímpares. Um swing novo vale a partir do próximo passo par.
void Motor::relogio(bool toca, double onde, double porAmostra) {
  if (!toca || !par.rodando()) swingUso = swing;
  par.poe(toca, onde / 2, porAmostra / 2); impar.poe(toca, (onde - 1 - swingUso) / 2, porAmostra / 2);
}
void Motor::bate(int64_t t) {
  passoAtual = (int) (t % PASSOS); const auto& b = passos[(size_t) maquina];
  for (int i = 0; i < MAQUINAS[(size_t) maquina].n; i++) if (b[(size_t) i] >> passoAtual & 1) toca(i);
}
void Motor::processa(float* L, float* R, int n) {
  const double mestre = MAQUINAS[(size_t) maquina].mestre; double x[128];
  for (int de = 0; de < n; de += 128) {
    const int q = std::min(128, n - de); std::fill(x, x + q, 0.0); int feito = 0;
    for (int i = 0; i < q && par.rodando(); i++) {
      int64_t t; const double onde = par.onde() * 2;
      const bool a = par.bate(t); if (a) { rende(x + feito, i - feito); feito = i; bate(2 * t); }
      int64_t u; if (impar.bate(u)) { rende(x + feito, i - feito); feito = i; bate(2 * u + 1); }
      if (a && std::abs(swingUso - swing) > 1e-9) { const double inc = (par.onde() * 2 - onde); swingUso = swing; impar.poe(true, (onde + inc - 1 - swing) / 2, inc / 2); }
    }
    rende(x + feito, q - feito);
    for (int i = 0; i < q; i++) { const double y = x[i] * mestre, g = lim.ganhoPara(y); L[de + i] = R[de + i] = (float) (atraso.passa(y, 288) * g); }
  }
  for (auto& a : aceso) a = std::max(0, a - n);
}

}  // namespace bt
