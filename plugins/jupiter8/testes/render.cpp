#include "../../comum/testes/render.h"
#include "../motor/Motor.h"
int main(int argc, char** argv) {
  return comum::renderiza<jup::Motor>(argc, argv, [](jup::Motor& m, const std::string& c) {
    std::string k; double v;
    if (c == "sp") { int s; std::cin >> s >> k >> v; const auto q = jup::campoPatch(k.c_str()); if (q) m.patch[(size_t) s].*q = v; return q != nullptr; }
    if (c == "g") { std::cin >> k >> v; const auto q = jup::campoGlobal(k.c_str()); if (q) m.poe(q, v); return q != nullptr; }
    if (c == "tune") { m.afina(); return true; }
    return false;
  });
}
