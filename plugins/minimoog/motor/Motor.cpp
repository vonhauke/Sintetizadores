#include "Motor.h"

namespace mm {

static const comum::Campo<Parametros> TABELA[] = {MM_CAMPOS(CAMPO_TABELA)};
double Parametros::*campo(const char* nome) { return comum::achaCampo(TABELA, nome); }
static double tempo(double v) { return .001 * std::pow(10000, v); }
// um ciclo desenhado em 2048 pontos, do qual a página tira 95 harmônicos
static double forma(int w, double f) {
  const auto tri = [](double x) { return x < .5 ? 4 * x - 1 : 3 - 4 * x; }; const auto torta = [](double x, double k) { return x < k ? -1 + 2 * x / k : 1 - 2 * (x - k) / (1 - k); };
  switch (w) { case 0: return tri(f); case 1: return .5 * tri(f) + .5 * torta(f, .22); case 2: return 2 * f - 1; case 3: return f < .5 ? 1 : -1; case 4: return f < 1. / 3 ? 1 : -1; default: return f < .2 ? 1 : -1; }
}

void Motor::prepara(double taxa) {
  if (fs != taxa || atual == -1) {
    fs = taxa; tri.prepara(fs, nos::coefTriangular); seno.prepara(fs, nos::coefSeno);
    for (int w = 0; w < 6; w++) {
      std::array<double, 96> A{}, B{}; for (int n = 1; n < 96; n++) { for (int i = 0; i < 2048; i++) { const double x = 2 * nos::PI * ((n * i) & 2047) / 2048, y = forma(w, i / 2048.0); A[(size_t) n] += y * std::cos(x) / 1024; B[(size_t) n] += y * std::sin(x) / 1024; } }
      ondas[(size_t) w].prepara(fs, [&](int n, double& a, double& b) { a = A[(size_t) n]; b = B[(size_t) n]; }, 96);
    }
  }
  cad.prepara(fs); sat = {}; np = 0; tecla.fill(false); presa = false; eF.pula(0); eV.pula(0); if (atual < 0) for (auto& x : hz) x.pula(440);
  aplica();
}
void Motor::aplica() {
  const auto lisa = [&](nos::Param& q, double v) { q.vai(v, .012, fs); }; const auto mudou = [&](double Parametros::*c) { return p.*c != ant.*c; };
  const double t = (p.tune - .5) * 400; lisa(det[0], t); lisa(det[1], t + (p.f2 - .5) * 1400); lisa(det[2], t + (p.f3 - .5) * 1400);
  lisa(niv[0], p.v1 * p.on1); lisa(niv[1], p.v2 * p.on2); lisa(niv[2], p.v3 * p.on3); lisa(nivN, p.vn * p.onN * .7);
  lisa(mA, 1 - p.modMix); lisa(mB, p.modMix); lisa(roda, p.modWheel); lisa(dOsc, p.oscMod * 1200); lisa(dFil, p.filtMod * 4800); lisa(hzL, .2 * std::pow(250, p.lfoRate));
  lisa(cad.corte, 20 * std::pow(2, p.cutoff * 10)); lisa(cad.q, p.emph * 22); lisa(cad.pre, 1 / (1 + p.emph * 1.6)); lisa(eCut, p.contour * 6000); lisa(cad.vol, p.volume * p.volume * 1.3);
  lisa(saida, p.mainOut); lisa(mestre, p.power); lisa(tom, p.a440 * .25); lisa(aOsc, p.modA < .5); lisa(aEnv, p.modA > .5); lisa(bRui, p.modB < .5); lisa(bLfo, p.modB > .5); lisa(sBr, p.noise < .5); lisa(sRo, p.noise > .5);
  if (mudou(&Parametros::bend)) eBend.vai(p.bend, .01, fs);
  if (atual >= 0) for (auto c : {&Parametros::r1, &Parametros::r2, &Parametros::r3, &Parametros::osc3k, &Parametros::kb1, &Parametros::kb2}) if (mudou(c)) { afina(atual, false); break; }
  ant = p;
}
void Motor::afina(int nota, bool desliza) {
  static constexpr int PE[6] = {-60, -24, -12, 0, 12, 24};
  const double tau = p.glideOn > .5 ? p.glide * p.glide * 1.5 / 4 : 0; const bool d = desliza && atual >= 0 && tau > .002; const auto poe = [&](nos::Param& q, double v) { if (d) q.vai(v, tau, fs); else q.pula(v); };
  const auto pe = [](double r) { return PE[(size_t) std::clamp((int) std::lround(r), 0, 5)]; };
  poe(hz[0], nos::hzDaNota(nota + pe(p.r1))); poe(hz[1], nos::hzDaNota(nota + pe(p.r2))); poe(hz[2], nos::hzDaNota((p.osc3k > .5 ? nota : 60) + pe(p.r3))); poe(track, (p.kb1 + p.kb2) / 3 * (nota - 60) * 100);
  atual = nota;
}
void Motor::envOn() {
  const auto um = [&](nos::Param& e, double a, double d, double s) { const double t = tempo(a); e.vai(1, std::max(t / 3, .0005), fs); e.depois(t, s, std::max(tempo(d) / 4, .001), fs); };
  um(eF, p.fA, p.fD, p.fS); um(eV, p.lA, p.lD, p.lS);
}
void Motor::envOff() { eF.vai(0, p.decayOn > .5 ? std::max(tempo(p.fD) / 4, .001) : .008, fs); eV.vai(0, p.decayOn > .5 ? std::max(tempo(p.lD) / 4, .001) : .008, fs); }
void Motor::notaOn(int n, int) {
  if (n < 0 || n > 127 || tecla[(size_t) n]) return;
  const bool legato = np > 0 || presa; tecla[(size_t) n] = true; presa = false; pilha[(size_t) np++] = n; afina(n, true); if (!legato) envOn();
}
void Motor::notaOff(int n) {
  if (n < 0 || n > 127 || !tecla[(size_t) n]) return;
  tecla[(size_t) n] = false; int i = np - 1; while (pilha[(size_t) i] != n) i--;
  const bool topo = i == np - 1; for (; i < np - 1; i++) pilha[(size_t) i] = pilha[(size_t) i + 1];
  np--;
  if (segura) { if (!np) presa = true; } else if (np) { if (topo) afina(pilha[(size_t) np - 1], true); } else envOff();
}
void Motor::hold(bool v) { segura = v; if (!v && presa) { presa = false; envOff(); } }
void Motor::panico() { np = 0; tecla.fill(false); presa = false; eF.vai(0, .005, fs); eV.vai(0, .005, fs); }
void Motor::processa(float* L, float* R, int n) {
  const auto onda = [&](double w) -> const nos::Onda& { return ondas[(size_t) std::clamp((int) std::lround(w), 0, 5)]; }; const auto &o1 = onda(p.w1), &o2 = onda(p.w2), &o3 = onda(p.w3);
  for (int i = 0; i < n; i++) {
    const double w = ruido.anda(); r0 = .99886 * r0 + w * .0555179; r1 = .99332 * r1 + w * .0750759; r2 = .969 * r2 + w * .153852; r3 = .8665 * r3 + w * .3104856; r4 = .55 * r4 + w * .5329522; r5 = -.7616 * r5 - w * .016898;
    const double rosa = (r0 + r1 + r2 + r3 + r4 + r5 + r6 + w * .5362) * .11; r6 = w * .115926;
    const double r = w * sBr.anda() + rosa * sRo.anda(), e = eF.anda(), m3 = e * aEnv.anda() * mA.valor() + (r * bRui.anda() + tri.le(fl, hzL.anda()) * bLfo.anda()) * mB.anda();
    const double rod = roda.anda(), dm = dOsc.anda(), b = eBend.anda() * 200;
    const double y3 = o3.le(f3, hz[2].anda() * nos::cents(det[2].anda() + b + m3 * rod * dm)), m = (m3 + y3 * aOsc.anda() * mA.anda()) * rod, c = b + m * dm;   // o Osc 3 não modula a si mesmo
    const double x = .38 * (o1.le(f1, hz[0].anda() * nos::cents(det[0].anda() + c)) * niv[0].anda() + o2.le(f2, hz[1].anda() * nos::cents(det[1].anda() + c)) * niv[1].anda() + y3 * niv[2].anda() + r * nivN.anda());
    const double y = cad.filtra(sat.passa(x, entrada), e * eCut.anda() + track.anda() + m * dFil.anda()) * eV.anda() * cad.vol.anda() * saida.anda();
    L[i] = R[i] = (float) cad.limita((y + seno.le(fa, 440) * tom.anda()) * mestre.anda());
  }
}

}  // namespace mm
