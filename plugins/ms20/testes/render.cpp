// Lê um cenário na entrada padrão (o mesmo que paridade.mjs aplica ao motor JavaScript) e grava o áudio em float32 mono.
#include <chrono>
#include <cstdio>
#include <iostream>
#include <map>
#include <string>

#include "../motor/Motor.h"
using namespace ms20;

int main(int argc, char** argv) {
  if (argc < 2) return 2;
  double fs; std::cin >> fs;
  Motor m(fs); auto& p = m.p;
  std::map<std::string, int*> I = {{"vco1Wave", &p.vco1Wave}, {"vco1Scale", &p.vco1Scale}, {"vco2Wave", &p.vco2Wave}, {"vco2Scale", &p.vco2Scale}, {"botao", &p.botao}};
  std::map<std::string, double*> D = {{"pw", &p.pw}, {"pitch", &p.pitch}, {"porta", &p.porta}, {"tune", &p.tune}, {"lvl1", &p.lvl1}, {"lvl2", &p.lvl2}, {"fmMg", &p.fmMg}, {"fmEg1", &p.fmEg1},
    {"hpCut", &p.hpCut}, {"hpPeak", &p.hpPeak}, {"hpMg", &p.hpMg}, {"hpEg2", &p.hpEg2}, {"lpCut", &p.lpCut}, {"lpPeak", &p.lpPeak}, {"lpMg", &p.lpMg}, {"lpEg2", &p.lpEg2},
    {"mgWave", &p.mgWave}, {"mgFreq", &p.mgFreq}, {"eg1Delay", &p.eg1Delay}, {"eg1Attack", &p.eg1Attack}, {"eg1Release", &p.eg1Release}, {"eg2Hold", &p.eg2Hold}, {"eg2Attack", &p.eg2Attack},
    {"eg2Decay", &p.eg2Decay}, {"eg2Sustain", &p.eg2Sustain}, {"eg2Release", &p.eg2Release}, {"volume", &p.volume}, {"espLevel", &p.espLevel}, {"espLow", &p.espLow}, {"espHigh", &p.espHigh},
    {"espCv", &p.espCv}, {"espThr", &p.espThr}, {"roda", &p.roda}};
  const auto acha = [](const char* const* l, int n, const std::string& s) { for (int i = 0; i < n; i++) if (s == l[i]) return i; return -1; };
  FILE* f = std::fopen(argv[1], "wb"); if (!f) return 2;
  std::string c, k, s; double v, seg = 0, cpu = 0;
  while (std::cin >> c) {
    if (c == "p") { std::cin >> k >> v; if (I.count(k)) *I[k] = (int) v; else if (D.count(k)) *D[k] = v; else return 3; m.atualiza(); }
    else if (c == "cabo") { std::cin >> k >> s; const int d = acha(DESTINOS, ND, k), o = acha(FONTES, NF, s); if (d < 0 || o < 0) return 3; m.cabo[(size_t) d] = o; }
    else if (c == "panico") m.panico();
    else {
      std::cin >> v;
      if (c == "on") m.notaOn((int) v); else if (c == "off") m.notaOff((int) v);
      else if (c == "r") {
        float L[128], R[128];
        for (int b = 0; b < (int) v; b++) {
          const auto t = std::chrono::steady_clock::now(); m.processa(L, R, 128);
          cpu += std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); seg += 128 / fs;
          std::fwrite(L, 4, 128, f);
        }
      } else return 3;
    }
  }
  std::fclose(f); std::printf("%.2f\n", 100 * cpu / seg);
}
