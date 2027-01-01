// Notas MIDI, velocidade, mute, hat que corta, sequenciador preso ao Live com swing, e muitas vozes juntas.
#include "../../comum/testes/teste.h"
#include "../motor/Motor.h"
#include <vector>
using bt::Motor;
static double pico(Motor& m, double s) { float L[480], R[480]; double p = 0; for (int i = 0; i < (int) (s * 100); i++) { m.processa(L, R, 480); for (float x : L) p = std::max(p, (double) std::abs(x)); } return p; }
static std::unique_ptr<Motor> novo(int maq = 0) { auto m = std::make_unique<Motor>(48000); m->trocaMaquina(maq); return m; }
// em que amostra cada toque começa: só o rimshot da 909, curto; o Live anda em blocos de `bloco`
static std::vector<int> ataques(Motor& m, double passos, double porAmostra, int bloco, double de = 0) {
  std::vector<int> r; std::vector<float> L((size_t) bloco), R((size_t) bloco); int calado = 9999; const int N = (int) (passos / porAmostra);
  for (int n = 0; n < N; n += bloco) { const int q = std::min(bloco, N - n); m.relogio(true, de + n * porAmostra, porAmostra); m.processa(L.data(), R.data(), q); for (int i = 0; i < q; i++) { if (std::abs(L[(size_t) i]) > 1e-3f) { if (calado > 800) r.push_back(n + i); calado = 0; } else calado++; } }
  return r;
}
int main() {
  // mapa: toda peça tem uma nota; notas fora do mapa não tocam
  for (int q = 0; q < bt::NM; q++) { int vistas = 0; for (int n = 0; n < 128; n++) { const int s = bt::somDaNota(q, n); OK(s < bt::MAQUINAS[(size_t) q].n); if (s >= 0) vistas |= 1 << s; } OK(vistas == (1 << bt::MAQUINAS[(size_t) q].n) - 1); OK(bt::somDaNota(q, 36) == 0); OK(bt::somDaNota(q, 60) < 0); }
  { auto m = novo(); OK(pico(*m, .2) < 1e-9); m->notaOn(36, 100); const double a = pico(*m, .5); OK(a > .05); pico(*m, 3); OK(pico(*m, .1) < 1e-9); m->notaOn(36, 30); const double b = pico(*m, .5); OK(perto(b / a, .3, .03)); pico(*m, 3); m->notaOn(60, 127); OK(pico(*m, .2) < 1e-9); }
  { auto m = novo(); m->ouve[0] = 0x7fff & ~1; m->notaOn(36, 100); OK(pico(*m, .2) < 1e-9); m->notaOn(38, 100); OK(pico(*m, .2) > .01); m->panico(); pico(*m, .2); OK(pico(*m, .2) < 1e-6); }
  { auto m = novo(); m->notaOn(46, 100); pico(*m, .05); const double a = pico(*m, .05); m->notaOn(42, 1); pico(*m, .05); OK(pico(*m, .05) < a * .1); }
  // sequenciador: 120 bpm = 8 passos por segundo, um toque por passo marcado, em qualquer tamanho de bloco
  for (int bloco : {64, 441, 1024}) for (double swing : {0., .5}) {
    auto m = novo(1); for (auto& p : m->passos[1]) p = 0; m->passos[1][5] = 0b0000'0000'0010'0101; m->swing = swing;
    const auto r = ataques(*m, 32, 8. / 48000, bloco); const double certo[] = {0, 2, 5 + swing, 16, 18, 21 + swing}; OK(r.size() == 6);
    if (r.size() == 6) for (size_t i = 0; i < 6; i++) OK(perto(r[i], certo[i] * 6000, 60));
  }
  // começar no meio do compasso, mudar o swing andando e parar
  { auto m = novo(1); for (auto& p : m->passos[1]) p = 0; m->passos[1][5] = 0xffff; OK(ataques(*m, 4, 8. / 48000, 256, 6.5).size() == 4); int q = 0; for (int k = 0; k < 8; k++) { m->swing = k % 2 ? .5 : 0; q += (int) ataques(*m, 2, 8. / 48000, 256, 2 * k).size(); } OK(q == 16); m->relogio(false, 0, 0); pico(*m, .5); OK(pico(*m, .5) < 1e-9); }
  // mais toques do que vozes, todas as máquinas e taxas
  for (int q = 0; q < bt::NM; q++) for (double fs : {44100., 96000.}) { auto m = novo(q); m->prepara(fs); for (int k = 0; k < 20; k++) { for (int i = 0; i < bt::NS; i++) m->toca(i, 1.27); const double p = pico(*m, .02); OK(p > .05 && p < 3); } m->trocaMaquina((q + 1) % bt::NM); pico(*m, 7); OK(pico(*m, .1) < 1e-9); }
  return fimDoTeste("teclas");
}
