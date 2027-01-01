#include "Motor.h"

namespace sh {

static const comum::Campo<Parametros> TABELA[] = {SH_CAMPOS(CAMPO_TABELA)};
double Parametros::*campo(const char* nome) { return comum::achaCampo(TABELA, nome); }
static double ataque(double v) { return .0015 * std::pow(2, v * 11); }
static double queda(double v) { return .004 * std::pow(2, v * 10); }
// o pulso da página: 63 harmônicos, com o nível médio fora
template <int QUARTO> static void coefPulso(int n, double& a, double& b) { const double d = QUARTO ? .25 : .5; a = 2 * std::sin(2 * nos::PI * n * d) / (nos::PI * n); b = 2 * (1 - std::cos(2 * nos::PI * n * d)) / (nos::PI * n); }

void Motor::prepara(double taxa) {
  fs = taxa; serra.prepara(fs, nos::coefSerra); tri.prepara(fs, nos::coefTriangular); quad.prepara(fs, coefPulso<0>, 64); p25.prepara(fs, coefPulso<1>, 64); cad.prepara(fs); pulso = {};
  fis.fill(-1); noArp.fill(false); nFis = np = conta = 0; env.pula(0); gate.pula(0); portao = false; resta = -1; livre = 1; rel = {}; randFase = 1;
  ant.lfoWave = -1; ant.arp = p.arp; aplica();
}
void Motor::largura() {
  const double v = p.pw; const int s = (int) p.pwmSrc;     // LFO, manual, envelope
  pwMan.vai(s == 1 ? v * .9 : s == 0 ? v * .45 : 0, .012, fs); pwLfo.vai(s == 0 ? v * .45 : 0, .012, fs); pwEnv.vai(s == 2 ? v * .9 : 0, .012, fs);
}
void Motor::aplica() {
  const auto lisa = [&](nos::Param& q, double v) { q.vai(v, .012, fs); }; const auto mudou = [&](double Parametros::*c) { return p.*c != ant.*c; };
  lisa(hzL, hzLfo()); lisa(lPitch, p.vcoMod * p.vcoMod * 1200); largura(); lisa(nPulse, p.pulse); lisa(nSaw, p.saw); lisa(nSub, p.sub); lisa(nNoise, p.noise);
  lisa(cad.corte, 25 * std::pow(2, p.vcfFreq * 9)); lisa(cad.q, p.vcfRes * 26); lisa(cad.pre, 1 / (1 + p.vcfRes * 1.8)); lisa(eCut, p.vcfEnv * 6000); lisa(lCut, p.vcfMod * p.vcfMod * 4800);
  lisa(cad.vol, p.volume * p.volume * 1.2); lisa(det, (p.tune - .5) * 200); lisa(bVco, p.bendVco * 1200); lisa(bVcf, p.bendVcf * 4800);
  lisa(sOsc, p.lfoWave < 1.5); lisa(sRand, p.lfoWave > 1.5 && p.lfoWave < 2.5); lisa(sNoise, p.lfoWave > 2.5); lisa(gEnv, p.vcaMode < .5); lisa(gGate, p.vcaMode > .5);
  if (mudou(&Parametros::bend)) bender(p.bend);
  if (atual >= 0) { if (mudou(&Parametros::vcfKybd)) lisa(track, p.vcfKybd * (atual - 60) * 100); if (mudou(&Parametros::subMode) || mudou(&Parametros::range)) afina(atual, false); }
  if (mudou(&Parametros::arp)) { conta = 0; if (arpLigado()) { np = 0; arpDasTeclas(); solta(true); } else tudoOff(); }
  ant = p;
}
void Motor::afina(int nota, bool desliza) {
  const double f = nos::hzDaNota(nota + 12 * (p.range - 1)), tau = p.porta * p.porta * 1.5 / 4, alvo[3] = {f, f / (p.subMode < .5 ? 2 : 4), p.vcfKybd * (nota - 60) * 100}; int i = 0;
  for (auto* q : {&hzSaw, &hzSub, &track}) { if (desliza && tau > .002) q->vai(alvo[i], tau, fs); else q->pula(alvo[i]); i++; }
  atual = nota;
}
void Motor::envOn() { const double a = ataque(p.A); env.vai(1, std::max(a / 3, .0005), fs); env.depois(a, p.S, std::max(queda(p.D) / 4, .001), fs); }
void Motor::envOff() { env.vai(0, std::max(queda(p.R) / 4, .001), fs); }
void Motor::solta(bool teclado) { gate.vai(0, .004, fs); envOff(); if (teclado) portao = false; }
void Motor::toca(int nota, bool legato, bool teclado) {
  afina(nota, p.portaSw < .5 || (p.portaSw > 1.5 && legato)); const bool pelaLfo = teclado && p.trig > 1.5;
  if (!legato) { gate.vai(1, .002, fs); if (pelaLfo) { lfoFase = 1; lfoSoltou = true; } else envOn(); } else if (p.trig < .5) envOn();
  if (teclado) portao = true;
}
void Motor::notaOn(int n, int) {
  if (n < 0 || n > 127 || fis[(size_t) n] >= 0) return;
  const int nota = n + (int) transposicao(); const bool vazio = nFis == 0; fis[(size_t) n] = nota + 64; nFis++;   // +64: a nota transposta pode ser negativa
  if (arpLigado()) { if (segura && vazio) noArp.fill(false); bool tinha = false; for (bool b : noArp) tinha = tinha || b; if (!tinha) livre = 1; noArp[(size_t) n] = true; return; }
  const bool legato = np > 0 || (segura && portao); pilha[(size_t) np++] = nota; toca(nota, legato, true);
}
void Motor::notaOff(int n) {
  if (n < 0 || n > 127 || fis[(size_t) n] < 0) return;
  const int nota = fis[(size_t) n] - 64; fis[(size_t) n] = -1; nFis--;
  if (arpLigado()) { if (!segura) noArp[(size_t) n] = false; return; }
  int i = np - 1; while (i >= 0 && pilha[(size_t) i] != nota) i--;
  const bool topo = i == np - 1; if (i >= 0) { for (; i < np - 1; i++) pilha[(size_t) i] = pilha[(size_t) i + 1]; np--; }
  if (segura) return;
  if (np) { if (topo) toca(pilha[(size_t) np - 1], true, true); } else solta(true);
}
void Motor::arpDasTeclas() { for (size_t i = 0; i < 128; i++) noArp[i] = fis[i] >= 0; livre = 1; }
void Motor::tudoOff() { np = 0; noArp.fill(false); conta = 0; solta(true); }
void Motor::panico() { tudoOff(); fis.fill(-1); nFis = 0; }
void Motor::hold(bool v) { if (v == segura) return; segura = v; if (!v) { if (arpLigado()) arpDasTeclas(); else if (nFis == 0) tudoOff(); } }
void Motor::passoDoArp() {
  int n = 0; std::array<int, 128> l; for (int i = 0; i < 128; i++) if (noArp[(size_t) i]) l[(size_t) n++] = i + (int) transposicao();
  if (!n) return;
  const int c = conta++, m = (int) p.arp; int i;           // sobe, sobe e desce, desce
  if (m == 1) i = c % n; else if (m == 3) i = n - 1 - c % n; else if (n == 1) i = 0; else { const int q = c % (2 * n - 2); i = q < n ? q : 2 * n - 2 - q; }
  toca(l[(size_t) i], false, false); resta = passoInc > 0 ? .5 / passoInc : fs / 16;
}
void Motor::processa(float* L, float* R, int n) {
  const auto& oSub = p.subMode > 1.5 ? p25 : quad; const auto& oLfo = p.lfoWave > .5 && p.lfoWave < 1.5 ? quad : tri; const bool noRand = p.lfoWave > 1.5 && p.lfoWave < 2.5; const double incLfo = hzLfo() / fs;
  for (int i = 0; i < n; i++) {
    if (int64_t t; rel.rodando()) { if (rel.bate(t) && arpLigado()) passoDoArp(); livre = 0; }
    else if (arpLigado()) { if (livre >= 1) { livre -= 1; passoDoArp(); } livre += passoInc; }
    if (resta >= 0 && (resta -= 1) < 0) solta(false);
    if (noRand) { if (randFase >= 1) { randFase -= 1; rand = sorte.anda(); } randFase += incLfo; }
    if (p.trig > 1.5 && portao && !arpLigado()) { if (lfoFase >= 1) { lfoFase -= 1; envOn(); lfoSoltou = false; } else if (!lfoSoltou && lfoFase >= .5) { envOff(); lfoSoltou = true; } lfoFase += incLfo; }

    const double lfo = oLfo.le(fLfo, hzL.anda()) * sOsc.anda() + rand * sRand.anda() + ruidoLfo.anda() * sNoise.anda(), e = env.anda(), b = eBend.anda();
    const double d = nos::cents(det.anda() + lfo * lPitch.anda() + b * bVco.anda()), s = serra.le(fSaw, hzSaw.anda() * d), u = oSub.le(fSub, hzSub.anda() * d);
    const double q = pulso.passa(s + pwMan.anda() + lfo * pwLfo.anda() + e * pwEnv.anda(), limiar);
    const double x = .42 * (s * nSaw.anda() + q * nPulse.anda() + u * nSub.anda() + ruido.anda() * nNoise.anda());
    const double y = cad.filtra(x, e * eCut.anda() + lfo * lCut.anda() + track.anda() + b * bVcf.anda());
    L[i] = R[i] = (float) cad.limita(y * (e * gEnv.anda() + gate.anda() * gGate.anda()) * cad.vol.anda());
  }
}

}  // namespace sh
