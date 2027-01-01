#include "Motor.h"

namespace tb {

static const comum::Campo<Parametros> TABELA[] = {TB_CAMPOS(CAMPO_TABELA)};
double Parametros::*campo(const char* nome) { return comum::achaCampo(TABELA, nome); }

void Motor::prepara(double taxa) {
  fs = taxa; serra.prepara(fs, nos::coefSerra); quad.prepara(fs, nos::coefQuadrada); cad.prepara(fs); fase = 0; np = 0; eF.pula(0); eA.pula(0); eV.pula(0);
  aplica();
}
void Motor::aplica() {
  const double c = 60 * std::pow(2, p.cutoff * 6.2);
  det.vai((p.tuning - .5) * 200, .01, fs); cad.corte.vai(c, .01, fs); cad.q.vai(p.reso * 24, .01, fs); cad.pre.vai(1 / (1 + p.reso * 1.6), .01, fs);
  qF.vai(p.envmod * 4200, .01, fs); qA.vai(p.accent * 3000, .01, fs); cad.vol.vai(p.volume * p.volume * 1.3, .02, fs);
}
void Motor::dispara(bool ac) {
  eV.vai(ac ? .5 * (1 + p.accent * .9) : .5, .0015, fs); eV.depois(.008, 0, 1.4, fs);
  const double tau = .2 * std::pow(10, p.decay) / 5; eF.vai(1, .0008, fs); eF.depois(.004, 0, ac ? std::min(tau, .05) : tau, fs);
  if (ac) { eA.vai(1, .0008, fs); eA.depois(.004, 0, .055, fs); } else eA.vai(0, .01, fs);
}
void Motor::notaOn(int n, int vel) {
  if (np >= 128) return;
  const double f = nos::hzDaNota(n); if (np) hz.vai(f, .02, fs); else { hz.pula(f); dispara(vel >= ACENTO); }   // ligada: desliza sem redisparar
  pilha[(size_t) np++] = n;
}
void Motor::notaOff(int n) {
  int i = np - 1; while (i >= 0 && pilha[(size_t) i] != n) i--;
  if (i < 0) return;
  const bool topo = i == np - 1; for (; i < np - 1; i++) pilha[(size_t) i] = pilha[(size_t) i + 1];
  if (--np == 0) fecha(); else if (topo) hz.vai(nos::hzDaNota(pilha[(size_t) np - 1]), .02, fs);
}
void Motor::processa(float* L, float* R, int n) {
  const auto& o = p.wave > .5 ? quad : serra;
  for (int i = 0; i < n; i++) {
    const double x = o.le(fase, hz.anda() * nos::cents(det.anda()));
    const double y = cad.filtra(x, eF.anda() * qF.anda() + eA.anda() * qA.anda());
    L[i] = R[i] = (float) cad.limita(y * eV.anda() * cad.vol.anda());
  }
}

}  // namespace tb
