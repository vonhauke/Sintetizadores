// comandos próprios: `m i` máquina, `t som` toca, `v som controle valor`
#include "../../comum/testes/render.h"
#include "../motor/Motor.h"
#include <cstring>
int main(int argc, char** argv) {
  nos::imitaAtrasos = true;
  return comum::renderiza<bt::Motor>(argc, argv, [](bt::Motor& m, const std::string& c) {
    if (c == "m") { int i; std::cin >> i; m.trocaMaquina(i); return true; }
    std::string s; std::cin >> s; const auto& M = bt::MAQUINAS[(size_t) m.maquina]; int k = 0; while (k < M.n && s != M.s[(size_t) k].id) k++; if (k == M.n) return false;
    if (c == "t") { m.toca(k); return true; }
    if (c != "v") return false;
    std::string p; double x; std::cin >> p >> x; for (auto& q : M.s[(size_t) k].p) if (q.id && p == q.id) { m.val[(size_t) m.maquina][(size_t) k][(size_t) q.c] = x; return true; }
    return false; });
}
