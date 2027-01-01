// Liga o nome de cada parâmetro (o mesmo da página) ao campo do motor, para o plugin e os testes não repetirem a lista.
// Uso: #define LISTA(X) X(nome, padrao) ...   struct Parametros { LISTA(CAMPO_DOUBLE) };   e, no .cpp, a tabela com CAMPO_TABELA.
#pragma once
#include <cstddef>
#include <cstring>
#define CAMPO_DOUBLE(nome, padrao) double nome = padrao;
#define CAMPO_TABELA(nome, padrao) {#nome, &Parametros::nome},
namespace comum {
template <class P> struct Campo { const char* nome; double P::*onde; };
template <class P, size_t N> double P::*achaCampo(const Campo<P> (&t)[N], const char* nome) {
  for (auto& c : t) if (std::strcmp(c.nome, nome) == 0) return c.onde;
  return nullptr;
}
}  // namespace comum
