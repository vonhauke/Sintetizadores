// As peças de áudio do navegador (Web Audio) refeitas em C++, para as páginas que montam o som com elas: TB-303, SH-101, Minimoog e baterias.
// Seguem o que o Chromium faz, menos os atrasos: a página soma uns 9 ms de filtros de reamostragem e do limitador; aqui fica menos de 1 ms.
// Sem JUCE. Só `prepara` e os construtores alocam.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace nos {

constexpr double PI = 3.14159265358979323846;
inline double deDb(double x) { return std::pow(10, x / 20); }
inline double emDb(double x) { return 20 * std::log10(x); }
inline double hzDaNota(double n) { return 440 * std::pow(2, (n - 69) / 12); }
inline double cents(double c) { return std::exp2(c / 1200); }

// AudioParam com setValueAtTime e setTargetAtTime; `depois` agenda a segunda fase de um envelope.
class Param {
 public:
  Param() = default;
  explicit Param(double x) : v(x), alvo(x) {}
  void pula(double x) { v = alvo = x; k = 0; falta = -1; }
  void vai(double x, double tau, double fs) { alvo = x; k = 1 - std::exp(-1 / (tau * fs)); falta = -1; }
  void depois(double seg, double x, double tau, double fs) { falta = std::llround(seg * fs); alvo2 = x; k2 = 1 - std::exp(-1 / (tau * fs)); }
  double anda() { if (falta >= 0 && falta-- == 0) { alvo = alvo2; k = k2; } const double x = v; v += (alvo - v) * k; return x; }
  double valor() const { return v; }

 private:
  double v = 0, alvo = 0, k = 0, alvo2 = 0, k2 = 0; long long falta = -1;
};

// PeriodicWave: um ciclo em tabelas de banda limitada, três por oitava, com o pico normalizado em 1.
class Onda {
 public:
  template <class F> void prepara(double fs, F coef, int nCoef = 1 << 20) {   // coef(n, a, b): a cos + b sen do harmônico n
    tam = fs <= 24000 ? 2048 : fs <= 88200 ? 4096 : 16384; faixas = (int) (0.5 + 3 * std::log2((double) tam)); base = fs / tam; escala = tam / fs;
    t.assign((size_t) (tam + 1) * (size_t) faixas, 0); std::vector<double> re((size_t) tam), im((size_t) tam); double norma = 1;
    for (int f = 0; f < faixas; f++) {
      std::fill(re.begin(), re.end(), 0); std::fill(im.begin(), im.end(), 0);
      const int n = std::min({(int) (std::exp2(-f / 3.0) * tam / 2), nCoef - 1, tam / 2 - 1});
      for (int h = 1; h <= n; h++) { double a = 0, b = 0; coef(h, a, b); re[(size_t) h] = a; im[(size_t) h] = -b; }
      fft(re, im); float* o = &t[(size_t) (tam + 1) * (size_t) f];
      if (f == 0) { double m = 0; for (double x : re) m = std::max(m, std::abs(x)); norma = m > 0 ? 1 / m : 1; }
      for (int i = 0; i < tam; i++) o[i] = (float) (re[(size_t) i] * norma);
      o[tam] = o[0];
    }
  }
  struct Ponto { const float* A; const float* B; double mix, anda; };           // as duas tabelas de uma frequência, para quem não a muda
  Ponto afina(double hz) const {
    const double r = std::abs(hz) / base, p = r > 0 ? std::clamp(1 + 3 * std::log2(r), 0.0, faixas - 1.0) : 0;
    const int a = (int) p, b = std::min(a + 1, faixas - 1); return {&t[(size_t) (tam + 1) * (size_t) a], &t[(size_t) (tam + 1) * (size_t) b], p - a, hz * escala / tam};
  }
  double le(double& fase, const Ponto& p) const {          // fase em voltas
    const double x = fase * tam; const auto i = (size_t) x; const double q = x - (double) i; const float* A = p.A + i; const float* B = p.B + i;
    const double ya = A[0] + (A[1] - A[0]) * q, yb = B[0] + (B[1] - B[0]) * q;
    fase += p.anda; fase -= std::floor(fase); if (fase >= 1) fase = 0;
    return ya + (yb - ya) * p.mix;
  }
  double le(double& fase, double hz) const { return le(fase, afina(hz)); }

 private:
  static void fft(std::vector<double>& re, std::vector<double>& im) {          // soma de X[h] e^(+i 2 pi h k / N)
    const size_t n = re.size();
    for (size_t i = 1, j = 0; i < n; i++) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); } }
    for (size_t l = 2; l <= n; l <<= 1) for (size_t k = 0; k < l / 2; k++) {
      const double w = 2 * PI * (double) k / (double) l, c = std::cos(w), s = std::sin(w);
      for (size_t i = k; i < n; i += l) { const size_t j = i + l / 2; const double x = re[j] * c - im[j] * s, y = re[j] * s + im[j] * c; re[j] = re[i] - x; im[j] = im[i] - y; re[i] += x; im[i] += y; }
    }
  }
  int tam = 0, faixas = 1; double base = 1, escala = 1; std::vector<float> t;
};
// formas prontas do OscillatorNode
inline void coefSerra(int n, double&, double& b) { b = 2 / (n * PI) * (n & 1 ? 1 : -1); }
inline void coefQuadrada(int n, double&, double& b) { b = n & 1 ? 4 / (n * PI) : 0; }
inline void coefTriangular(int n, double&, double& b) { const double x = 2 / (n * PI); b = n & 1 ? 2 * x * x * ((n - 1) >> 1 & 1 ? -1 : 1) : 0; }
inline void coefSeno(int n, double&, double& b) { b = n == 1; }

// BiquadFilterNode lowpass, highpass e bandpass (Q em dB nos dois primeiros). Acima de metade da taxa, o passa-baixas deixa passar tudo.
class Biquad {
 public:
  void passaBaixa(double hz, double qDb, double fs) { if (hz >= fs / 2) { b0 = 1; b1 = b2 = a1 = a2 = 0; return; } const auto [c, a] = base(hz, deDb(qDb), fs); poe((1 - c) / 2, 1 - c, (1 - c) / 2, c, a); }
  void passaAlta(double hz, double qDb, double fs) { if (hz >= fs / 2) { b0 = b1 = b2 = a1 = a2 = 0; return; } const auto [c, a] = base(hz, deDb(qDb), fs); poe((1 + c) / 2, -1 - c, (1 + c) / 2, c, a); }
  void passaFaixa(double hz, double q, double fs) { const auto [c, a] = base(hz, q, fs); poe(a, 0, -a, c, a); }
  double passa(double x) { const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; }
  void copia(const Biquad& o) { b0 = o.b0; b1 = o.b1; b2 = o.b2; a1 = o.a1; a2 = o.a2; }
  void zera() { x1 = x2 = y1 = y2 = 0; }

 private:
  struct Par { double c, a; };
  static Par base(double hz, double q, double fs) { const double w = 2 * PI * std::clamp(hz, 1e-3, fs * 0.49999) / fs; return {std::cos(w), std::sin(w) / (2 * q)}; }
  void poe(double x0, double x1_, double x2_, double c, double a) { const double n = 1 / (1 + a); b0 = x0 * n; b1 = x1_ * n; b2 = x2_ * n; a1 = -2 * c * n; a2 = (1 - a) * n; }
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
};

// Sobe e desce uma oitava de taxa (meia-banda de 31 pontos, 7,5 amostras de atraso em cada sentido)
class Dobra {
 public:
  void sobe(double x, double& a, double& b) { p = (p + 15) & 15; u[p] = u[p + 16] = x; b = u[p + 7]; double s = 0; for (size_t i = 0; i < 16; i++) s += nucleo()[i] * u[p + i]; a = s; }
  double desce(double a, double b) { q = (q + 15) & 15; d[q] = d[q + 16] = a; e[q] = e[q + 16] = b; double s = 0; for (size_t i = 0; i < 16; i++) s += nucleo()[i] * d[q + i]; return 0.5 * (s + e[q + 8]); }

 private:
  static const std::array<double, 16>& nucleo() {
    static const std::array<double, 16> h = [] {
      const auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= x * x / (4.0 * k * k); s += t; } return s; };
      std::array<double, 16> r{}; double soma = 0;
      for (int i = 0; i < 16; i++) { const double z = i - 7.5, w = z / 8; r[(size_t) i] = std::sin(PI * z) / (PI * z) * i0(6 * std::sqrt(1 - w * w)) / i0(6); soma += r[(size_t) i]; }
      for (auto& x : r) x /= soma;
      return r; }();
    return h;
  }
  std::array<double, 32> u{}, d{}, e{}; size_t p = 0, q = 0;
};

// WaveShaperNode: curva de 2048 pontos lida com interpolação
class Curva {
 public:
  template <class F> explicit Curva(F f, int n = 2048) : c((size_t) n) { for (int i = 0; i < n; i++) c[(size_t) i] = (float) f((double) i / (n - 1) * 2 - 1); }
  double operator()(double x) const {
    const double v = 0.5 * (x + 1) * (double) (c.size() - 1); if (!(v > 0)) return c.front(); if (v >= (double) (c.size() - 1)) return c.back();
    const auto i = (size_t) v; return c[i] + (v - (double) i) * (double) (c[i + 1] - c[i]);
  }

 private:
  std::vector<float> c;
};
// Só nos testes: repõe os atrasos do navegador, para as duas saídas ficarem alinhadas.
inline bool imitaAtrasos = false;
struct Atraso { std::array<double, 512> b{}; size_t p = 0; double passa(double x, size_t n) { if (!imitaAtrasos) return x; p = (p + 1) & 511; b[p] = x; return b[(p - n) & 511]; } };
struct Satura2x { Dobra d; Atraso t; double passa(double x, const Curva& c) { double a, b; d.sobe(x, a, b); return t.passa(d.desce(c(a), c(b)), 128 - 15); } };
struct Satura4x { Dobra f, g; Atraso t; double passa(double x, const Curva& c) { double a, b, p, q, r[2]; f.sobe(x, a, b); int i = 0; for (double y : {a, b}) { g.sobe(y, p, q); r[i++] = g.desce(c(p), c(q)); } return t.passa(f.desce(r[0], r[1]), 192 - 22); } };

// DynamicsCompressorNode com joelho, ganho de compensação e soltura adaptativa. Sem o atraso de 6 ms com que ele olha à frente.
class Compressor {
 public:
  Compressor(double limiar, double joelho_, double razao, double ataque_, double soltura_) : lim(limiar), joelho(joelho_), incl(1 / razao), ataque(ataque_), soltura(soltura_) {
    limLin = deDb(lim); k = achaK(); joelhoDb = lim + joelho; joelhoLin = deDb(joelhoDb); yJoelhoDb = emDb(curvaJoelho(joelhoLin, k)); comp = std::pow(1 / satura(1), 0.6);
  }
  void prepara(double fs) {
    media = 0; ganho = 1; maxDif = -1; conta = 0; ta = std::max(0.001, ataque) * fs; ts = 0.0025 * fs;
    const double r = soltura * fs, y1 = r * 0.09, y2 = r * 0.16, y3 = r * 0.42, y4 = r * 0.98;
    kA = y1; kB = -1.5788320352845888 * y1 + 2.3305837032074286 * y2 - 0.9141194204840429 * y3 + 0.1623677525612032 * y4;
    kC = 0.5334142869106424 * y1 - 1.272736789213631 * y2 + 0.9258856042207512 * y3 - 0.18656310191776226 * y4;
    kD = 0.08783463138207234 * y1 - 0.1694162967925622 * y2 + 0.08588057951595272 * y3 - 0.00429891410546283 * y4;
    kE = -0.042416883008123074 * y1 + 0.1115693827987602 * y2 - 0.09764676325265872 * y3 + 0.028494263462021576 * y4;
  }
  double ganhoPara(double x) {                             // x: a maior entrada entre os canais; devolve o ganho a aplicar
    if (conta-- <= 0) {
      conta = 31; alvo = std::asin(std::clamp(media, 0.0, 1.0)) / (PI / 2); double dif = alvo > 0 && ganho > 0 ? emDb(ganho / alvo) : INFINITY;   // sem medida ainda: vale 1 dB (ou -1)
      if (alvo > ganho) { maxDif = -1; const double z = 0.25 * (std::clamp(std::isfinite(dif) ? dif : -1, -12.0, 0.0) + 12); taxa = deDb(5 / (kA + z * (kB + z * (kC + z * (kD + z * kE))))); }
      else { if (!std::isfinite(dif)) dif = 1; if (maxDif < dif) maxDif = dif; taxa = 1 - std::pow(0.25 / std::max(0.5, maxDif), 1 / ta); }
    }
    x = std::abs(x); const double at = x <= 0.0001 ? 1 : satura(x) / x;
    if (at > media) { const double d = std::max(2.0, -emDb(at)); media += (at - media) * (deDb(d / ts) - 1); } else media = at;
    if (media > 1) media = 1;
    if (taxa < 1) ganho += (alvo - ganho) * taxa; else ganho = std::min(1.0, ganho * taxa);
    return comp * std::sin(PI / 2 * ganho);
  }

 private:
  double curvaJoelho(double x, double k_) const { return x < limLin ? x : limLin + (1 - std::exp(-k_ * (x - limLin))) / k_; }
  double satura(double x) const { return x < joelhoLin ? curvaJoelho(x, k) : deDb(yJoelhoDb + incl * (emDb(x) - joelhoDb)); }
  double achaK() const {                                   // o k em que a inclinação no fim do joelho é a da razão
    const double x = deDb(lim + joelho), x2 = x * 1.001; double a = 0.1, b = 10000, m = 5;
    for (int i = 0; i < 15; i++) { const double s = x < limLin ? 1 : (emDb(curvaJoelho(x2, m)) - emDb(curvaJoelho(x, m))) / (emDb(x2) - emDb(x)); if (s < incl) b = m; else a = m; m = std::sqrt(a * b); }
    return m;
  }
  double lim, joelho, incl, ataque, soltura, limLin, k, joelhoDb, joelhoLin, yJoelhoDb, comp;
  double media = 0, ganho = 1, maxDif = -1, alvo = 0, taxa = 1, ta = 1, ts = 1, kA = 0, kB = 0, kC = 0, kD = 0, kE = 0; int conta = 0;
};

struct Ruido { uint32_t s = 22222; double anda() { s = s * 1664525u + 1013904223u; return (double) (int32_t) s / 2147483648.0; } };

// O caminho comum às três páginas monofônicas: dois passa-baixas, saturação, passa-altas, amplificador, volume e limitador.
struct Cadeia {
  Param corte, q, pre{1}, vol; Biquad f1, f2, hp; Satura2x sat; Curva curva; Atraso atraso; Compressor lim{-8, 6, 12, 0.003, 0.15}; double fs = 48000, hzHp;
  Cadeia(double drive, double hzHp_) : curva([drive](double x) { return std::tanh(drive * x) / std::tanh(drive); }), hzHp(hzHp_) {}
  void prepara(double fs_) { fs = fs_; f1.zera(); f2.zera(); hp.zera(); sat = {}; hp.passaAlta(hzHp, -3, fs); lim.prepara(fs); }
  double filtra(double x, double detune) {                 // até antes do amplificador
    const double hz = corte.anda() * cents(detune); f1.passaBaixa(hz, q.anda(), fs); f2.passaBaixa(hz, -2, fs);
    return hp.passa(sat.passa(f2.passa(f1.passa(x)) * pre.anda(), curva));
  }
  double limita(double x) { const double g = lim.ganhoPara(x); return atraso.passa(x, 288) * g; }
};

}  // namespace nos
