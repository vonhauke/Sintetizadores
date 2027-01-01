// Corpo dos programas render: lê um cenário na entrada padrão (o mesmo que paridade.mjs aplica ao motor JavaScript)
// e grava o áudio em float32, blocos de 128 alternando esquerda e direita. Comandos próprios do motor vão para `outro`.
#pragma once
#include <chrono>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
namespace comum {
template <class Motor, class Outro> int renderiza(int argc, char** argv, Outro outro) {
  if (argc < 2) return 2;
  double fs; std::cin >> fs;
  const auto m = std::make_unique<Motor>(fs);
  FILE* f = std::fopen(argv[1], "wb"); if (!f) return 2;
  std::string c; double seg = 0, cpu = 0;
  while (std::cin >> c) {
    if (c == "on") { int n, v; std::cin >> n >> v; m->notaOn(n, v); }
    else if (c == "off") { int n; std::cin >> n; m->notaOff(n); }
    else if (c == "panico") m->panico();
    else if (c == "r") {
      int q; std::cin >> q; float L[128], R[128];
      for (int b = 0; b < q; b++) {
        const auto t = std::chrono::steady_clock::now(); m->processa(L, R, 128);
        cpu += std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); seg += 128 / fs;
        std::fwrite(L, 4, 128, f); std::fwrite(R, 4, 128, f);
      }
    }
    else if (!outro(*m, c)) { std::fprintf(stderr, "comando desconhecido: %s\n", c.c_str()); return 3; }
  }
  std::fclose(f); std::printf("%.2f\n", 100 * cpu / seg); return 0;
}
}  // namespace comum
