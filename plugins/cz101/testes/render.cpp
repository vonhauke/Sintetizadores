#include "../../comum/testes/render.h"
#include "../motor/Motor.h"
int main(int argc, char** argv) {
  return comum::renderiza<cz::Motor>(argc, argv, [](cz::Motor& m, const std::string& c) {
    if (c == "tom" || c == "tom2") { int* v = reinterpret_cast<int*>(c == "tom" ? &m.tom : &m.tom2); for (int i = 0; i < cz::NT; i++) std::cin >> v[i]; return true; }
    if (c == "sust") { int v; std::cin >> v; m.pedal(v != 0); return true; }
    if (c != "p") return false;
    std::string k; double v; std::cin >> k >> v; auto& p = m.p;
    if (k == "vol") p.vol = v; else if (k == "bend") p.bend = v;
    else { bool achou = false; for (auto [nome, onde] : {std::pair<const char*, int*>{"solo", &p.solo}, {"mix", &p.mix}, {"mixLevel", &p.mixLevel}, {"portOn", &p.portOn}, {"portTime", &p.portTime}, {"vibOn", &p.vibOn}, {"bendRange", &p.bendRange}, {"master", &p.master}, {"transp", &p.transp}}) if (k == nome) { *onde = (int) v; achou = true; } return achou; }
    return true;
  });
}
