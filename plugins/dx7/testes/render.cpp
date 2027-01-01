#include "../../comum/testes/render.h"
#include "../motor/Motor.h"
int main(int argc, char** argv) {
  return comum::renderiza<dx::Motor>(argc, argv, [](dx::Motor& m, const std::string& c) {
    if (c == "inicial") return true;                       // a voz com que o motor nasce
    if (c == "patch") { int* v = reinterpret_cast<int*>(&m.p); for (int i = 0; i < dx::NP; i++) std::cin >> v[i]; return true; }
    if (c == "sus") { int v; std::cin >> v; m.pedal(v != 0); return true; }
    std::string k; double v; std::cin >> k >> v; auto& g = m.g;
    const char* ctl[] = {"wheel", "foot", "breath", "at"};
    if (c == "ctl") { if (k == "bend") { g.bend = v; return true; } for (size_t i = 0; i < 4; i++) if (k == ctl[i]) { g.cv[i] = v; return true; } return false; }
    if (c != "g") return false;
    if (k == "vol") { g.vol = v; return true; }
    for (auto [nome, onde] : {std::pair<const char*, int*>{"tune", &g.tune}, {"mono", &g.mono}, {"bendRange", &g.bendRange}, {"bendStep", &g.bendStep}, {"portaModo", &g.portaModo}, {"gliss", &g.gliss}, {"portaTime", &g.portaTime}}) if (k == nome) { *onde = (int) v; return true; }
    for (size_t i = 0; i < 4; i++) for (auto [nome, onde] : {std::pair<const char*, int*>{"range", &g.ctl[i].range}, {"pitch", &g.ctl[i].pitch}, {"amp", &g.ctl[i].amp}, {"bias", &g.ctl[i].bias}}) if (k == std::string(ctl[i]) + "." + nome) { *onde = (int) v; return true; }
    return false;
  });
}
