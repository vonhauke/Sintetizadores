// O que fica entre o MIDI e qualquer motor: Hold e contagem de teclas. Sem JUCE e sem alocação.
// O motor precisa ter notaOn(int), notaOff(int) e panico().
#pragma once
#include <array>
#include <cstddef>

namespace comum {

template <class Motor>
class Teclas {
 public:
  explicit Teclas(Motor& m) : motor(m) {}
  void zera() { fisicas.fill(0); presas.fill(false); }

  void notaOn(int n) {
    if (n < 0 || n > 127) return;
    const bool antes = soando(n); fisicas[(size_t) n]++; if (segura) presas[(size_t) n] = true;
    if (!antes) motor.notaOn(n);
  }
  void notaOff(int n) {
    if (n < 0 || n > 127 || !fisicas[(size_t) n]) return;
    fisicas[(size_t) n]--;
    if (!soando(n)) motor.notaOff(n);
  }
  void hold(bool v) {
    if (v == segura) return;
    segura = v;
    for (int n = 0; n < 128; n++) {
      if (v) presas[(size_t) n] = fisicas[(size_t) n] > 0;
      else if (presas[(size_t) n]) { presas[(size_t) n] = false; if (!fisicas[(size_t) n]) motor.notaOff(n); }
    }
  }
  void soltaTudo() { zera(); motor.panico(); }             // corta tudo, inclusive o Hold
  bool soando(int n) const { return fisicas[(size_t) n] > 0 || presas[(size_t) n]; }

 private:
  Motor& motor;
  std::array<int, 128> fisicas{}; std::array<bool, 128> presas{}; bool segura = false;
};

}  // namespace comum
