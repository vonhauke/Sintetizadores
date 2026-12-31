#include "Execucao.h"

#include <algorithm>
#include <cmath>

namespace m106 {

void Execucao::prepara(double taxa) {
  fs = taxa; motor.prepara(taxa);
  fisicas.fill(0); presas.fill(false); hostTocava = false; livre = false; indiceAtual = -1; passo = notaSeq = -1;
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
void Execucao::soltaTudo() { fisicas.fill(0); presas.fill(false); notaSeq = -1; motor.panico(); }

void Execucao::silencia() {
  if (notaSeq >= 0) motor.seqOff(notaSeq);
  notaSeq = -1; passo = -1; indiceAtual = -1;
}
void Execucao::ligaSeq(bool v, bool carregado) {
  if (v == ligado) return;
  ligado = v;
  if (!v) { silencia(); livre = false; }
  else if (!hostTocava && !carregado) { livre = true; posLivre = 0; indiceAtual = -1; }
}

// entra no passo `indice` (semicolcheias desde o zero do host, ou desde o Play com o host parado)
void Execucao::entra(long long indice) {
  indiceAtual = indice; passo = (int) (((indice % 16) + 16) % 16);
  const auto& s = seq[(size_t) passo];
  if (s.modo != 'n') return;                               // pausa e ligadura não disparam; a duração da nota já conta as ligaduras
  if (notaSeq >= 0) motor.seqOff(notaSeq);
  int lig = 0; while (passo + 1 + lig < 16 && seq[(size_t) (passo + 1 + lig)].modo == 'l') lig++;
  notaSeq = s.nota; motor.seqOn(notaSeq);
  fimNota = ((double) indice + lig + 0.6) * 0.25;          // mesma articulação da página: 60 % do último passo
}

void Execucao::processa(float* L, float* R, int n, const Transporte& t) {
  if (t.tocando != hostTocava) { silencia(); livre = false; hostTocava = t.tocando; }
  const bool anda = ligado && (t.tocando || livre) && t.bpm > 0;
  if (!anda) { motor.processa(L, R, n); return; }

  const double porAmostra = t.bpm / 60 / fs, ini = t.tocando ? t.ppq : posLivre;
  if (t.tocando && indiceAtual != -1 && std::abs(ini - esperada) > 0.02) silencia();   // loop ou salto no tempo
  constexpr double EPS = 1e-6;
  for (int i = 0; i < n;) {
    const double pos = ini + i * porAmostra;
    if (notaSeq >= 0 && pos + EPS >= fimNota) { motor.seqOff(notaSeq); notaSeq = -1; }
    const long long idx = (long long) std::floor((pos + EPS) * 4);
    if (idx != indiceAtual) {
      // no começo ou depois de um salto, espera o próximo passo se já passou da cabeça deste
      const bool cabeca = pos - (double) idx * 0.25 < 0.02;
      if (indiceAtual != -1 || cabeca) entra(idx);
    }
    double prox = (double) (idx + 1) * 0.25; if (notaSeq >= 0) prox = std::min(prox, fimNota);
    const int seg = std::clamp((int) std::ceil((prox - pos - EPS) / porAmostra), 1, n - i);
    motor.processa(L + i, R + i, seg); i += seg;
  }
  esperada = ini + n * porAmostra; if (!t.tocando) posLivre = esperada;
}

}  // namespace m106
