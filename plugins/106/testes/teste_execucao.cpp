// Hold, pânico e sequenciador (seção Review Focus do plano).
#include <cmath>
#include <cstdio>
#include <vector>
#include "../motor/Execucao.h"
using namespace m106;

static int falhas = 0;
#define OK(c) do { if (!(c)) { falhas++; std::printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)

struct Mesa {
  Motor m; Execucao e{m}; double fs = 48000; Transporte t;
  Mesa() {
    m.p.envS = 100; m.p.envR = 0; m.p.vcaGate = 0; e.prepara(fs);
    for (auto& s : e.seq) s = {48, 'n'};
  }
  // processa `seg` segundos em blocos de `b` e devolve os inícios de som (s) e o RMS do último décimo de segundo
  std::vector<double> inicios; double nivel = 0;
  void anda(double seg, int b = 256) {
    std::vector<float> L((size_t) b), R((size_t) b); inicios.clear(); double ant = 0, soma = 0; int q = 0; const int N = (int) (seg * fs) / b;
    double silencio = 1;
    for (int i = 0; i < N; i++) {
      e.processa(L.data(), R.data(), b, t); if (t.tocando) t.ppq += b * t.bpm / 60 / fs;
      double r = 0; for (float x : L) r += x * x;
      r = std::sqrt(r / b);
      if (r > 0.003 && ant <= 0.003 && silencio > 0.01) inicios.push_back(i * b / fs);
      silencio = r <= 0.003 ? silencio + b / fs : 0; ant = r;
      if (i * b / fs > seg - 0.1) { soma += r * r; q++; }
    }
    nivel = q ? std::sqrt(soma / q) : 0;
  }
};

int main() {
  { Mesa x; x.e.notaOn(60); x.anda(0.5); OK(x.nivel > 0.01); x.e.notaOff(60); x.anda(0.5); OK(x.nivel < 1e-4); }
  { Mesa x; x.e.notaOn(60); x.anda(0.2); x.e.soltaTudo(); x.anda(0.5); OK(x.nivel < 1e-4); }                                   // pânico corta mesmo com o envelope sustentando
  { Mesa x; x.e.hold(true); x.e.notaOn(60); x.e.notaOff(60); x.anda(0.5); OK(x.nivel > 0.01); x.e.hold(false); x.anda(0.5); OK(x.nivel < 1e-4); }
  { Mesa x; x.e.notaOn(60); x.e.hold(true); x.e.hold(false); x.anda(0.3); OK(x.nivel > 0.01); x.e.notaOff(60); x.anda(0.5); OK(x.nivel < 1e-4); }   // tecla ainda apertada continua
  { Mesa x; x.e.notaOn(60); x.e.notaOn(60); x.e.notaOff(60); x.anda(0.3); OK(x.nivel > 0.01); x.e.notaOff(60); x.anda(0.5); OK(x.nivel < 1e-4); }   // mesma nota pela tela e pelo MIDI
  { Mesa x; x.m.p.assign = 0; x.e.notaOn(60); x.e.notaOn(64); x.anda(0.2); x.e.soltaTudo(); x.m.p.assign = 2; x.m.atualiza(); x.e.notaOff(60); x.e.notaOff(64); x.anda(0.5); OK(x.nivel < 1e-4); }   // troca do modo de vozes
  // sequenciador, 120 bpm: um passo a cada 125 ms
  { Mesa x; x.e.ligaSeq(true); x.anda(2); OK(x.inicios.size() == 16); if (x.inicios.size() == 16) OK(std::abs(x.inicios[8] - x.inicios[0] - 1.0) < 0.012); OK(x.e.passoAtual() == 15); x.e.ligaSeq(false); x.anda(0.5); OK(x.nivel < 1e-4); OK(x.e.passoAtual() == -1); }
  { Mesa x; x.e.ligaSeq(true, true); x.anda(1); OK(x.inicios.empty()); x.t.tocando = true; x.anda(1); OK(x.inicios.size() == 8); }        // projeto salvo com Play ligado: espera o Live
  { Mesa x; x.t.tocando = true; x.e.ligaSeq(true); x.anda(0.16); x.t.tocando = false; x.anda(0.5); OK(x.nivel < 1e-4); x.anda(1); OK(x.inicios.empty()); }   // Live parou no meio
  { Mesa x; x.t.tocando = true; x.t.ppq = 0; x.e.ligaSeq(true); x.anda(0.55); x.t.ppq = 2.0; x.anda(0.02); OK(x.e.passoAtual() == 8); x.t.ppq = 0; x.anda(0.02); OK(x.e.passoAtual() == 0); }   // loop e salto
  { Mesa x; x.t.tocando = true; x.t.ppq = 0.1; x.e.ligaSeq(true); x.anda(0.05); OK(x.inicios.empty()); x.anda(0.1); OK(x.inicios.size() == 1); }   // começa no meio de um passo: entra no próximo
  { Mesa x; x.t.tocando = true; x.t.ppq = -1; x.e.ligaSeq(true); x.anda(0.02); OK(x.e.passoAtual() == 12); }   // contagem antes do zero
  { Mesa x; for (auto& s : x.e.seq) s.modo = 'p'; x.e.seq[0].modo = 'n'; x.e.seq[1].modo = x.e.seq[2].modo = 'l'; x.e.ligaSeq(true); x.anda(0.3); OK(x.nivel > 0.01); x.anda(0.25); OK(x.nivel < 1e-4); }   // ligadura
  { Mesa a, b; for (auto* x : {&a, &b}) { x->t.tocando = true; x->e.ligaSeq(true); } a.anda(1.95, 64); b.anda(1.95, 480); OK(a.inicios.size() == b.inicios.size()); }   // tamanho do bloco não muda as notas
  std::printf(falhas ? "%d falha(s)\n" : "execução: tudo certo\n", falhas); return falhas ? 1 : 0;
}
