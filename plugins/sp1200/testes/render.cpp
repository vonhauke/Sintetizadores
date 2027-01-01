#include <algorithm>
#include "../../comum/testes/render.h"
#include "../motor/Motor.h"
struct Mesa : sp::Motor {                                  // guarda o que no plugin fica com a janela
  using Motor::Motor;
  sp::Banco b; sp::Programa p; bool roda = false; double pos = 0, inc = 0;
  void notaOn(int n, int v) { toca(n, v); }
  void notaOff(int) {}
  void panico() { cala(); }
  void processa(float* L, float* R, int n) { relogio(roda, pos, inc); Motor::processa(L, R, n); pos += n * inc; }
};
int main(int argc, char** argv) {
  double bpm = 120;
  return comum::renderiza<Mesa>(argc, argv, [&](Mesa& m, const std::string& c) {
    auto le = [] { double x; std::cin >> x; return x; }; auto i = [&] { return (int) le(); };
    if (c == "som") { const auto k = (size_t) i(); auto d = std::make_shared<std::vector<int16_t>>((size_t) i()); for (auto& x : *d) x = (int16_t) i(); m.b.som[k] = d; m.poeBanco(&m.b); m.p.corte[k] = {0, 0}; m.poePrograma(&m.p); return true; }
    if (c == "sp") { const auto k = (size_t) i(); auto& p = m.par[k]; p.nivel = i(); p.val = i(); p.modo = i(); p.canal = i(); m.p.corte[k][0] = i(); m.p.corte[k][1] = i(); return true; }
    if (c == "toca") { const int k = i(), v = i(), t = i(); m.toca(k, v, t); return true; }
    if (c == "g") { bpm = le(); m.mixVol = le(); m.metVol = le(); m.ac = i(); m.metro = i(); m.aloc = i(); m.solo = i(); m.cru = i(); return true; }
    if (c == "rep") { const int k = i(), v = i(), t = i(); m.repete(k, v, t, i() != 0); return true; }
    if (c == "run") { const double fs = le(); m.roda = true; m.rec = i() != 0; m.inc = bpm * 24 / (fs * 60); m.pos = m.inc; return true; }   // a página conta a primeira amostra
    if (c == "seg") { const int comp = i(), num = i(), den = i(), sw = i(), n = i(); std::vector<sp::Ev> e((size_t) n); for (auto& x : e) { x.t = i(); x.som = i(); x.vel = i(); x.tune = i(); }
      m.p.segs = {sp::fazSeg(comp, num, den, sw, e)}; m.p.ordem = {0}; m.poePrograma(&m.p); return true; }
    return false;
  });
}
