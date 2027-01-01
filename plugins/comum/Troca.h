// Entrega um objeto pronto da janela para o áudio, sem alocar, apagar nem esperar do lado do áudio.
#pragma once
#include <atomic>
#include <utility>

namespace comum {

template <class T>
class Troca {
 public:
  Troca() = default;
  Troca(const Troca&) = delete; Troca& operator=(const Troca&) = delete;
  ~Troca() { apaga(novo.load()); apaga(usados.load()); delete atual; }
  // só a thread de mensagens; aproveita para apagar os que o áudio já largou
  void poe(T x) { apaga(usados.exchange(nullptr)); if (No* n = novo.exchange(new No{std::move(x)})) delete n; }
  // só o áudio: se chegou um novo, mostra-o a `usa` enquanto o anterior ainda existe
  template <class F> void pega(F usa) {
    No* x = novo.exchange(nullptr); if (x == nullptr) return;
    usa(x->v);
    if (No* a = std::exchange(atual, x)) { a->prox = usados.load(); while (!usados.compare_exchange_weak(a->prox, a)) {} }
  }

 private:
  struct No { T v; No* prox = nullptr; };
  static void apaga(No* n) { while (n != nullptr) delete std::exchange(n, n->prox); }
  std::atomic<No*> novo{nullptr}, usados{nullptr}; No* atual = nullptr;
};

}  // namespace comum
