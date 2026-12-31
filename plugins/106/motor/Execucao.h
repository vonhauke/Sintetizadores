// O que fica entre o MIDI e o motor: Hold e sequenciador de 16 passos no andamento do host. Sem JUCE e sem alocação.
#pragma once
#include <array>
#include "Motor.h"

namespace m106 {

struct Passo { int nota = 60; char modo = 'n'; };          // 'n' nota, 'p' pausa, 'l' liga (prolonga a anterior)
using Sequencia = std::array<Passo, 16>;

struct Transporte {
  bool tocando = false;                                    // o host está tocando
  double ppq = 0;                                          // posição em semínimas no começo do bloco
  double bpm = 120;
};

class Execucao {
 public:
  explicit Execucao(Motor& m) : motor(m) {}
  void prepara(double taxa);

  void notaOn(int n);
  void notaOff(int n);
  void hold(bool v);
  void soltaTudo();                                        // corta tudo, inclusive o Hold (o sequenciador segue ligado)

  Sequencia seq;
  // `carregado` = o estado veio de um projeto salvo: não começa a tocar com o host parado
  void ligaSeq(bool v, bool carregado = false);
  void processa(float* L, float* R, int n, const Transporte& t);
  int passoAtual() const { return passo; }                 // -1 = parado
  bool soando(int n) const { return fisicas[(size_t) n] > 0 || presas[(size_t) n]; }

 private:
  void silencia();
  void entra(long long indice);

  Motor& motor; double fs = 48000;
  std::array<int, 128> fisicas{}; std::array<bool, 128> presas{}; bool segura = false;
  bool ligado = false, livre = false, hostTocava = false;
  double posLivre = 0, esperada = 0;                       // em semínimas
  long long indiceAtual = -1; int passo = -1, notaSeq = -1; double fimNota = 0;
};

}  // namespace m106
