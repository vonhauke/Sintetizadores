// Relógio dos sequenciadores: segue a posição do Live e dispara cada pulso uma vez, na amostra certa. Sem JUCE e sem alocação.
#pragma once
#include <cmath>
#include <cstdint>

namespace comum {

class Relogio {
 public:
  // no começo de cada trecho: o Live está tocando? em que pulso está, e quantos pulsos anda por amostra
  void poe(bool toca, double onde, double porAmostra) {
    if (toca && (!roda || std::abs(onde - pos) > FOLGA)) prox = (int64_t) std::ceil(onde - FOLGA);   // começo, salto ou loop: não repete o pulso que já passou
    roda = toca; pos = onde; inc = porAmostra;
  }
  bool bate(int64_t& t) {                                  // uma vez por amostra
    if (!roda) return false;
    const bool sim = pos + 1e-9 >= (double) prox; pos += inc;
    if (sim) t = prox++;
    return sim && t >= 0;                                  // a contagem antes do compasso 1 não toca
  }
  bool rodando() const { return roda; }
  double onde() const { return pos; }

 private:
  static constexpr double FOLGA = 0.02;                    // o Live arredonda a posição de um bloco para o outro
  bool roda = false; double pos = 0, inc = 0; int64_t prox = 0;
};

}  // namespace comum
