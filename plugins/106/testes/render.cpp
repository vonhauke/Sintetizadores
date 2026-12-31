// Lê um cenário na entrada padrão (o mesmo que paridade.mjs aplica ao motor JavaScript) e grava o áudio em float32 estéreo.
#include <chrono>
#include <cstdio>
#include <iostream>
#include <map>
#include <string>

#include "../motor/Motor.h"

int main(int argc, char** argv) {
  if (argc < 2) return 2;
  double fs; std::cin >> fs;
  m106::Motor m(fs); auto& p = m.p;
  std::map<std::string, int*> I = {{"lfoRate", &p.lfoRate}, {"lfoDelay", &p.lfoDelay}, {"dcoLfo", &p.dcoLfo}, {"pwm", &p.pwm}, {"noise", &p.noise}, {"vcfFreq", &p.vcfFreq},
    {"vcfRes", &p.vcfRes}, {"vcfEnv", &p.vcfEnv}, {"vcfLfo", &p.vcfLfo}, {"vcfKybd", &p.vcfKybd}, {"vcaLevel", &p.vcaLevel}, {"envA", &p.envA}, {"envD", &p.envD}, {"envS", &p.envS},
    {"envR", &p.envR}, {"sub", &p.sub}, {"range", &p.range}, {"pulse", &p.pulse}, {"saw", &p.saw}, {"chorus", &p.chorus}, {"pwmMan", &p.pwmMan}, {"envNeg", &p.envNeg},
    {"vcaGate", &p.vcaGate}, {"hpf", &p.hpf}, {"porta", &p.porta}, {"portaOn", &p.portaOn}, {"assign", &p.assign}};
  std::map<std::string, double*> D = {{"volume", &p.volume}, {"bendDco", &p.bendDco}, {"bendVcf", &p.bendVcf}, {"bendLfo", &p.bendLfo}, {"bend", &p.bend}, {"lfoTrig", &p.lfoTrig}};
  FILE* f = std::fopen(argv[1], "wb"); if (!f) return 2;
  std::string c, k; double v, seg = 0, cpu = 0;
  while (std::cin >> c) {
    if (c == "p") { std::cin >> k >> v; if (I.count(k)) *I[k] = (int) v; else if (D.count(k)) *D[k] = v; else return 3; m.atualiza(); }
    else if (c == "panico") m.panico();
    else {
      std::cin >> v;
      if (c == "on") m.notaOn((int) v); else if (c == "off") m.notaOff((int) v); else if (c == "pedal") m.pedal(v != 0);
      else if (c == "r") {
        float L[128], R[128];
        for (int b = 0; b < (int) v; b++) {
          const auto t = std::chrono::steady_clock::now(); m.processa(L, R, 128);
          cpu += std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); seg += 128 / fs;
          std::fwrite(L, 4, 128, f); std::fwrite(R, 4, 128, f);
        }
      } else return 3;
    }
  }
  std::fclose(f); std::printf("%.2f\n", 100 * cpu / seg);
}
