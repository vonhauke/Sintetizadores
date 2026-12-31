#include "Execucao.h"

namespace m106 {

void Execucao::prepara(double taxa) {
  motor.prepara(taxa); fisicas.fill(0); presas.fill(false);
}

void Execucao::notaOn(int n) {
  if (n < 0 || n > 127) return;
  const bool antes = soando(n); fisicas[(size_t) n]++; if (segura) presas[(size_t) n] = true;
  if (!antes) motor.notaOn(n);
}
void Execucao::notaOff(int n) {
  if (n < 0 || n > 127 || !fisicas[(size_t) n]) return;
  fisicas[(size_t) n]--;
  if (!soando(n)) motor.notaOff(n);
}
void Execucao::hold(bool v) {
  if (v == segura) return;
  segura = v;
  for (int n = 0; n < 128; n++) {
    if (v) presas[(size_t) n] = fisicas[(size_t) n] > 0;
    else if (presas[(size_t) n]) { presas[(size_t) n] = false; if (!fisicas[(size_t) n]) motor.notaOff(n); }
  }
}
void Execucao::soltaTudo() { fisicas.fill(0); presas.fill(false); motor.panico(); }

}  // namespace m106
