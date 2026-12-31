// O que fica entre o MIDI e o motor: Hold e contagem de teclas. Sem JUCE e sem alocação.
#pragma once
#include <array>
#include "Motor.h"

namespace m106 {

class Execucao {
 public:
  explicit Execucao(Motor& m) : motor(m) {}
  void prepara(double taxa);

  void notaOn(int n);
  void notaOff(int n);
  void hold(bool v);
  void soltaTudo();                                        // corta tudo, inclusive o Hold
  bool soando(int n) const { return fisicas[(size_t) n] > 0 || presas[(size_t) n]; }

 private:
  Motor& motor;
  std::array<int, 128> fisicas{}; std::array<bool, 128> presas{}; bool segura = false;
};

}  // namespace m106
