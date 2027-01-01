// O relógio do sequenciador: começo, loop do Live, salto, song, gravação e apagamento.
#include <vector>
#include "../../comum/testes/teste.h"
#include "../motor/Motor.h"
using namespace sp;
struct Mesa {
  Motor m{48000}; Banco b; Programa p; double pulso = 0; std::vector<int> toques; static constexpr double INC = 24 * 2 / 48000.0;   // 120 bpm
  Mesa() { for (auto& s : b.som) s = std::make_shared<std::vector<int16_t>>(60, (int16_t) 1500); m.poeBanco(&b); m.cru = 1; }   // estalos curtos
  void liga() { m.poePrograma(&p); }
  // anda `pulsos` e devolve quantos ataques ouviu
  int anda(double pulsos, bool toca = true, double erro = 0) {
    float L[160], R[160]; int n = 0; const int blocos = (int) std::lround(pulsos / (160 * INC));
    for (int k = 0; k < blocos; k++) { m.relogio(toca, pulso + (k & 1 ? erro : -erro), INC); m.processa(L, R, 160); if (toca) pulso += 160 * INC; for (float x : L) { const bool alto = std::abs(x) > 0.02f; if (alto && quieto > 300) n++; quieto = alto ? 0 : quieto + 1; } }
    return n;
  }
  int quieto = 1000;
};
int main() {
  { Mesa x; x.p.segs = {fazSeg(1, 4, 4, 12, {{0, 0, 31, -1}, {24, 0, 31, -1}, {48, 0, 31, -1}, {90, 0, 31, -1}})}; x.p.ordem = {0}; x.liga();
    OK(x.anda(96) == 4); OK(x.anda(96) == 4);              // dá a volta
    OK(x.anda(50, false) == 0);                            // Live parado
    x.pulso = 0; OK(x.anda(192, true, 1e-7) == 8);         // o arredondamento do Live não repete nem perde pulsos
    x.pulso = 24 * 400 + 10; OK(x.anda(20) == 1);          // salto para o meio do compasso
    x.pulso = -96; OK(x.anda(96) == 0); OK(x.anda(20) == 1); }   // contagem antes do compasso 1
  // swing muda a hora, não a quantidade
  { Mesa x; x.p.segs = {fazSeg(1, 4, 4, 17, {{6, 0, 31, -1}, {12, 0, 31, -1}})}; x.p.ordem = {0}; x.liga(); OK(x.p.segs[0].quando[0] == 9 && x.p.segs[0].quando[1] == 17); OK(x.anda(96) == 2); }
  // song: toca os segmentos na ordem e para no fim
  { Mesa x; x.p.segs = {fazSeg(1, 4, 4, 12, {{0, 0, 31, -1}}), fazSeg(1, 2, 4, 12, {{0, 1, 31, -1}, {24, 1, 31, -1}})}; x.p.ordem = {0, 1, 0}; x.p.song = true; x.liga(); OK(x.anda(96) == 1); OK(x.anda(48) == 2); OK(x.anda(96) == 1); OK(x.anda(200) == 0); }
  // gravar: a nota vai para o painel já corrigida, e não soa de novo nesta passada
  { Mesa x; x.p.segs = {fazSeg(1, 4, 4, 12, {})}; x.p.ordem = {0}; x.liga(); x.m.rec = true; x.m.metro = 0; x.anda(22); x.m.toca(5, 20, -1, true); OK(x.m.ns == 1 && x.m.saida[0].t == 24 && x.m.saida[0].som == 5 && x.m.saida[0].vel == 20 && !x.m.saida[0].apaga);
    x.p.segs = {fazSeg(1, 4, 4, 12, {{24, 5, 20, -1}})}; x.liga(); OK(x.anda(74) == 1); OK(x.anda(96) == 1);
    x.m.ns = 0; x.m.apaga(5, true); OK(x.anda(96) == 0); OK(x.m.ns == 1 && x.m.saida[0].apaga && x.m.saida[0].t == 24); x.m.apaga(5, false); x.m.ns = 0;
    x.m.rec = false; x.m.toca(5, 20, -1, true); OK(x.m.ns == 0); }
  // TAP/REPEAT seguro, com o Live parado e tocando
  { Mesa x; x.p.segs = {fazSeg(1, 4, 4, 12, {})}; x.p.ordem = {0}; x.liga(); x.m.ac = 12; x.m.repete(3, 31, -1, true); OK(x.anda(100, false) == 8); OK(x.anda(96) == 8); x.m.repete(3, 31, -1, false); OK(x.anda(48) == 0); }
  // sem programa nem amostras nada quebra; trocar a amostra cala só o som trocado
  { Motor m; float L[64], R[64]; m.relogio(true, 0, 0.001); m.toca(0); m.toca(99); m.processa(L, R, 64); OK(std::abs(L[63]) < 1e-9f); }
  { Mesa x; auto longa = std::make_shared<std::vector<int16_t>>(20000, (int16_t) 900); x.b.som[0] = x.b.som[1] = longa; x.m.poeBanco(&x.b); x.m.toca(0); x.m.toca(1); Banco c = x.b; c.som[1] = std::make_shared<std::vector<int16_t>>(*longa); x.m.poeBanco(&c); OK(x.m.soando(0) && !x.m.soando(1)); }
  return fimDoTeste("sequenciador");
}
