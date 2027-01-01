// render das páginas feitas com nós do navegador: `v nome valor` muda um controle
#pragma once
#include "render.h"
#include "../Nos.h"
template <class M, class F> int renderizaMono(int argc, char** argv, F campo) {
  nos::imitaAtrasos = true;
  return comum::renderiza<M>(argc, argv, [&](M& m, const std::string& c) { if (c != "v") return false; std::string k; double x; std::cin >> k >> x; const auto q = campo(k.c_str()); if (!q) return false; m.p.*q = x; m.aplica(); return true; });
}
