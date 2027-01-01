#include "../../comum/testes/render.h"
#include "../motor/Motor.h"
int main(int argc, char** argv) {
  return comum::renderiza<arp::Motor>(argc, argv, [](arp::Motor& m, const std::string& c) {
    std::string a, b; double v;
    if (c == "p") { std::cin >> a >> v; const auto f = arp::campo(a.c_str()); if (!f) return false; m.p.*f = v; m.atualiza(); return true; }
    if (c == "cabo") { std::cin >> a >> b; const int s = arp::saida(a.c_str()), e = arp::entrada(b.c_str()); if (s < 0 || e < 0) return false; m.cabo[(size_t) e] = s; m.religa(); return true; }
    if (c == "manual") { std::cin >> v; m.manual(v != 0); return true; }
    return false;
  });
}
