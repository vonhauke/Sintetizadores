// Motor de som do Monza 303, a partir do grafo de 303/index.html. Sem sequenciador: nota ligada à anterior desliza; velocidade alta acentua.
#pragma once
#include <array>
#include "Campos.h"
#include "Nos.h"

namespace tb {

#define TB_CAMPOS(X) X(tuning, .5) X(cutoff, .38) X(reso, .7) X(envmod, .55) X(decay, .4) X(accent, .65) X(volume, .7) X(wave, 0)
struct Parametros { TB_CAMPOS(CAMPO_DOUBLE) };
double Parametros::*campo(const char* nome);
constexpr int ACENTO = 110;                                // velocidade a partir da qual a nota é acentuada

class Motor {
 public:
  explicit Motor(double taxa = 48000) { prepara(taxa); }
  using Ajustes = Parametros; Parametros p;
  void prepara(double taxa);
  void aplica();                                           // depois de mudar p
  void notaOn(int n, int vel = 100);
  void notaOff(int n);
  void panico() { np = 0; fecha(); }
  void processa(float* L, float* R, int n);

 private:
  void dispara(bool acento);
  void fecha() { eV.vai(0, .005, fs); }
  double fs = 48000, fase = 0; nos::Onda serra, quad; nos::Param hz{65.4}, det, eF, eA, eV, qF, qA; nos::Cadeia cad{2.2, 28};
  std::array<int, 128> pilha{}; int np = 0;
};

}  // namespace tb
