// Motor de som do Monza 106: 6 vozes, DCO -> VCF -> VCA, depois HPF, nível e chorus.
// Tradução do bloco <script id="dsp"> de 106-original/index.html; as letras (a), (b), (c) remetem a docs/pesquisa/106.md.
// Sem JUCE e sem alocação depois de prepara(). As contas são em double, como no JavaScript, para dar o mesmo resultado.
#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace m106 {

constexpr int NV = 6;                    // (a) seis vozes
constexpr int OS = 2;                    // osciladores e filtro a 2x a taxa de amostragem
constexpr double PASSO_S = 4.2335e-3;    // (b) período do laço do firmware

struct Parametros {
  int lfoRate = 60, lfoDelay = 0, dcoLfo = 0, pwm = 0, noise = 0, vcfFreq = 80, vcfRes = 0, vcfEnv = 0, vcfLfo = 0, vcfKybd = 127;
  int vcaLevel = 94, envA = 0, envD = 60, envS = 127, envR = 30, sub = 0;
  int range = 1, pulse = 0, saw = 1, chorus = 0, pwmMan = 1, envNeg = 0, vcaGate = 0, hpf = 1;
  double volume = 0.8, bendDco = 0.17, bendVcf = 0, bendLfo = 0.5, bend = 0, lfoTrig = 0;
  int porta = 0, portaOn = 0, assign = 0;
};

class Motor {
 public:
  explicit Motor(double taxa = 48000) { prepara(taxa); }
  void prepara(double fs);               // aloca e zera tudo, menos os parâmetros

  Parametros p;                          // depois de mudar algo aqui, chamar atualiza()
  void atualiza();

  void notaOn(int n);
  void notaOff(int n);
  void seqOn(int n);                     // notas do sequenciador, contadas à parte
  void seqOff(int n);
  void seqPara();
  void pedal(bool v);
  void panico();

  void processa(float* L, float* R, int n);

 private:
  struct Voz {
    int i = 0, nota = -1; bool gate = false, ativa = false; int64_t idade = 0;
    double afin = 60, alvo = 60, ph = 0, inc = 0.01, sub = 1;
    int env = 0, fase = 0;
    double z1 = 0, z2 = 0, z3 = 0, z4 = 0, cut = 60, cutT = 60, vca = 0, vcaT = 0, pw = 0.5, pwT = 0.5, g = 0.1;
  };
  struct Lista {                         // conjunto ordenado de notas, sem alocação
    std::array<int, 128> v{}; int q = 0;
    void tira(int n);
    void poe(int n) { tira(n); v[(size_t) q++] = n; }
  };

  void dispara(Voz& v, int n);
  void solta(int n);
  void passoGlobal();
  void passoVoz(Voz& v);
  void voz(Voz& v, float* buf, int ini, int n);
  void bloco(float* L, float* R, int n);
  double le(double d) const;

  static constexpr int MAX = 512;        // processa() divide blocos maiores
  double fs = 48000, fs2 = 96000;
  std::vector<float> gTab;
  double aCut = 0, aVca = 0;
  std::array<Voz, NV> vozes;
  std::array<int, 128> conta{}, seq{};
  bool pedalOn = false, armado = true; Lista presas, pilha;
  int64_t relogio = 0; int ultima = NV - 1;
  struct { int acc = 0; bool sobe = true, neg = false; double tri = 0; int espera = 0, rampa = 0; bool emEspera = true; double amp = 0; } lfo;
  double lenFenda = 0, ateFenda = 0; int fenda = 0;
  std::array<float, MAX * OS> mix{}, ruido{};
  std::array<float, MAX> mono{};
  int32_t semente = 22222, sementeCh = 777;
  std::array<float, 30> hb{}; double hbC = 0; std::array<float, 128> hbBuf{}; int hbPos = 0;
  double dc = 0, aDc = 0, hpLp = 0; std::array<double, 4> aHp{};
  double b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0; std::array<double, 2> bqE{}, bqL{}, bqR{};
  std::array<float, 2048> chBuf{}; int chPos = 0; double chFase = 0, chMix = 0, chHz = 0.513;
  double gSerra = 0, gPulso = 0, gSub = 0, gRuido = 0, k = 0, gNivel = 1, gVol = 1; bool vivo = false;
};

}  // namespace m106
