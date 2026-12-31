#include "Motor.h"

#include <algorithm>
#include <cmath>

namespace m106 {
namespace {
const double PI = std::acos(-1.0);

// Math.round do JavaScript: metades sobem
double arred(double x) { return std::floor(x + 0.5); }

struct Tabelas {
  std::array<int, 128> lfo{}, atk{}, dec{}, porta{}, dcoLfo{};
  std::array<float, 258> vca{};
  Tabelas() {
    // (b) incremento do acumulador do LFO por laço, índice = RATE
    const int ini[] = {5, 15, 25, 40, 55, 70, 80, 90};
    const int fim[] = {1214, 1266, 1318, 1370, 1422, 1474, 1526, 1580, 1650, 1720, 1800, 1880, 1960, 2040, 2140, 2240,
                       2340, 2440, 2540, 2640, 2740, 2840, 2940, 3040, 3160, 3280, 3400, 3550, 3700, 3850, 4000, 4096};
    size_t q = 0;
    for (int x : ini) lfo[q++] = x;
    for (int i = 0; i < 56; i++) lfo[q++] = 100 + 10 * i;
    for (int i = 0; i < 32; i++) lfo[q++] = 666 + 16 * i;
    for (int x : fim) lfo[q++] = x;
    // (b) soma por laço no ataque (e na espera do DELAY TIME); nível cheio = 0x3FFF
    const double pts[][2] = {{64, 127.5}, {86, 66.5}, {107, 34.2}, {121, 26.8}, {122, 26}, {127, 21}};
    atk[0] = 0x4000;
    for (int i = 1; i < 128; i++) {
      if (i <= 63) { atk[(size_t) i] = (int) arred(8192.0 / i); continue; }
      for (int j = 0; j < 5; j++) {
        const double a = pts[j][0], va = pts[j][1], b = pts[j + 1][0], vb = pts[j + 1][1];
        if (i <= b) { atk[(size_t) i] = (int) arred(va + (vb - va) * (i - a) / (b - a)); break; }
      }
    }
    // (b) multiplicador por laço (fração de 65536) no decaimento e no release
    const int n[] = {4, 1, 10, 28, 22, 58, 4}, d[] = {0x2000, 0x1000, 0x800, 0x80, 0xC, 4, 1};
    dec[0] = 0x1000; q = 1;
    for (int s = 0; s < 7; s++) for (int i = 0; i < n[s]; i++, q++) dec[q] = dec[q - 1] + d[s];
    // (b) passo do portamento por laço, em 1/256 de semitom; 0 = sem deslize
    for (int i = 1; i < 128; i++)
      porta[(size_t) i] = i <= 25 ? 255 - 8 * (i - 1) : i <= 47 ? 63 - 2 * (i - 25) : std::max(1, (int) arred(18 * std::pow(0.9625, i - 48)));
    // (b) profundidade do LFO no DCO (0..255 = 0..±400 cents (a))
    for (int i = 0; i < 128; i++)
      dcoLfo[(size_t) i] = i < 3 ? 0 : i < 64 ? i - 2 : i < 96 ? 62 + 2 * (i - 64) : std::min(255, 128 + 4 * (i - 96));
    // (b) conversor do CV do VCA: (10·e − Ve)/22k = 1e-14·exp(Ve/0,026), normalizado
    auto cur = [](double e) {
      double lo = -1, hi = 10 * e + 1e-9;
      for (int i = 0; i < 60; i++) { const double m = (lo + hi) / 2; if ((10 * e - m) / 22000 > 1e-14 * std::exp(m / 0.026)) lo = m; else hi = m; }
      return std::max(0.0, (10 * e - lo) / 22000);
    };
    const double top = cur(1);
    for (int i = 0; i < 258; i++) vca[(size_t) i] = (float) (cur(std::min(1.0, i / 256.0)) / top);
  }
};
const Tabelas T;

const int T_RAMPA[] = {65535, 1049, 524, 350, 256, 256, 256, 256};   // (b) rampa do DELAY TIME, índice = valor >> 4
const double P_SUB[] = {0.00154, 0.01251, 0.10875, 0.22125, 0.33576, 0.45206, 0.5575, 0.67178, 0.78447, 0.91132, 1};   // (b) medido
const double P_RUIDO[] = {0, 0.0096, 0.0706, 0.1366, 0.2029, 0.2693, 0.3357, 0.4021, 0.4686, 0.535, 0.6014, 0.6679, 0.7343, 0.8008, 0.8672, 0.9337, 1};   // (b)
const double P_RES[] = {0, 0.304, 0.63, 0.967, 1.304, 1.632, 1.945, 2.235, 2.498, 2.73, 2.928, 3.09, 3.24, 3.439, 3.632, 3.836, 4.098};   // (b)
const double RES_FATOR = 1.05;   // (c) para a auto-oscilação começar perto de 120/127
const double P_CORTE[] = {5.7339, 10.6, 19.7, 36.5, 67.2, 124.2, 229.6, 424.8, 796.3, 1471.5, 2725.3, 5047.9, 9297.3, 16779.2, 27875.5, 40583.6, 50792.1};   // (b) Hz
const double VOZ_DESVIO[] = {0.2, -0.3, 0.35, -0.15, 0.1, -0.38};    // (c) tolerância do corte por voz, em passos
const double G_SERRA = 0.6, G_PULSO = 0.5, G_SUB = 0.75, G_RUIDO = 1.2;   // (b) níveis relativos na mistura
const double SAT_VCF = 0.27, G_VOZ = 0.12;                           // (c)
const double CH_CENTRO = 3.505e-3, CH_PROF = 1.845e-3, CH_HZ[] = {0, 0.513, 0.863}, CH_DIR = 0.65, CH_ATR = 0.78, CH_RUIDO = 2e-4, CH_CORTE = 9661;   // (b)/(c)

template <size_t N> double curva(const double (&pts)[N], int v) {
  const double x = v / 127.0 * (double) (N - 1); const int i = std::min((int) N - 2, (int) std::floor(x));
  return pts[i] + (pts[i + 1] - pts[i]) * (x - i);
}
double corteHz(double x) {
  x = std::clamp(x, 0.0, 127.0);
  const int i = std::min(15, (int) std::floor(x / 8)); const double w = i < 15 ? 8 : 7;
  return P_CORTE[i] * std::pow(P_CORTE[i + 1] / P_CORTE[i], (x - i * 8) / w);
}
inline double blep(double t) {   // resíduo de um degrau de -1 para +1 limitado em banda, t em amostras, de -2 a 2
  if (t < -1) { const double a = t + 2; return a * a * a * a / 12; }
  if (t < 0) return 1 + (4 * t - 2 * t * t * t - 0.75 * t * t * t * t) / 3;
  if (t < 1) return -1 + (4 * t - 2 * t * t * t + 0.75 * t * t * t * t) / 3;
  const double a = 2 - t; return -a * a * a * a / 12;
}
int multFirmware(int v, int c) {   // (b) multiplicação 16x16 do firmware, que descarta um produto parcial
  return (v >> 8) * (c >> 8) + (((v >> 8) * (c & 255)) >> 8) + (((v & 255) * (c >> 8)) >> 8);
}
inline int32_t sorteia(int32_t s) { return (int32_t) ((uint32_t) s * 1664525u + 1013904223u); }
inline double limitador(double l) {   // (c) linear até 0,7 e nunca passa de 1
  if (l > 0.7) return 0.7 + 0.3 * std::tanh((l - 0.7) / 0.3);
  if (l < -0.7) return -0.7 - 0.3 * std::tanh((-l - 0.7) / 0.3);
  return l;
}
}  // namespace

void Motor::Lista::tira(int n) {
  for (int i = 0; i < q; i++) if (v[(size_t) i] == n) { for (int j = i + 1; j < q; j++) v[(size_t) j - 1] = v[(size_t) j]; q--; return; }
}

void Motor::prepara(double taxa) {
  fs = taxa; fs2 = fs * OS;
  gTab.assign(127 * 16 + 2, 0.0f);
  for (size_t i = 0; i < gTab.size(); i++) gTab[i] = (float) std::tan(PI * std::min(corteHz((double) i / 16), 0.45 * fs2) / fs2);
  aCut = 1 - std::exp(-1 / (522e-6 * fs2));    // (b) RC do CV do VCF
  aVca = 1 - std::exp(-1 / (687e-6 * fs2));    // (b) RC do CV do VCA
  for (int i = 0; i < NV; i++) { vozes[(size_t) i] = Voz(); vozes[(size_t) i].i = i; vozes[(size_t) i].ph = (double) i / NV; }
  conta.fill(0); seq.fill(0); pedalOn = false; armado = true; presas.q = pilha.q = 0; relogio = 0; ultima = NV - 1;
  lfo = {}; lenFenda = PASSO_S * fs / NV; ateFenda = lenFenda; fenda = 0;
  semente = 22222; sementeCh = 777;
  // decimador de meia banda (59 coeficientes, janela de Kaiser)
  auto i0 = [](double x) { double s = 1, t = 1; for (int j = 1; j < 30; j++) { t *= (x / (2 * j)) * (x / (2 * j)); s += t; } return s; };
  hb.fill(0); double soma = 0.5;
  for (int j = 1; j < 30; j += 2) { hb[(size_t) j] = (float) (std::sin(PI * j / 2) / (PI * j) * i0(8 * std::sqrt(1 - (j / 29.5) * (j / 29.5))) / i0(8)); soma += 2 * (double) hb[(size_t) j]; }
  for (int j = 1; j < 30; j += 2) hb[(size_t) j] = (float) ((double) hb[(size_t) j] / soma);
  hbC = 0.5 / soma; hbBuf.fill(0); hbPos = 0;
  dc = 0; aDc = 1 - std::exp(-2 * PI * 1.5 / fs); hpLp = 0;
  aHp = {1 - std::exp(-2 * PI * 59.4 / fs), 0, 1 - std::exp(-2 * PI * 236 / fs), 1 - std::exp(-2 * PI * 754 / fs)};
  const double w = 2 * PI * CH_CORTE / fs, al = std::sin(w) / (2 * std::sqrt(0.5)), c = std::cos(w), a0 = 1 + al;
  b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = (1 - c) / 2 / a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
  bqE = bqL = bqR = {}; chBuf.fill(0); chPos = 0; chFase = chMix = 0; chHz = CH_HZ[1];
  atualiza();
}

void Motor::atualiza() {
  gSerra = p.saw ? G_SERRA : 0; gPulso = p.pulse ? G_PULSO : 0;
  gSub = G_SUB * curva(P_SUB, p.sub); gRuido = G_RUIDO * curva(P_RUIDO, p.noise);
  k = RES_FATOR * curva(P_RES, p.vcfRes);
  vivo = k >= 3.9;   // perto da auto-oscilação o filtro de todas as vozes fica rodando, como no circuito
  gNivel = std::pow(10.0, (-10 + 20 * p.vcaLevel / 127.0) / 20);   // (b) ±10 dB
  gVol = p.volume * p.volume;                                      // (c)
  if (p.chorus) chHz = CH_HZ[p.chorus];
}

/* ---- teclas e atribuição de vozes ---- */
void Motor::notaOn(int n) {
  if (n < 0 || n > 127) return;
  presas.tira(n);
  if (++conta[(size_t) n] > 1) return;
  const bool vazio = std::none_of(vozes.begin(), vozes.end(), [](const Voz& v) { return v.gate; });
  if (vazio && armado) { lfo.espera = 0; lfo.rampa = 0; lfo.emEspera = true; lfo.amp = 0; armado = false; }   // (b) rearma o DELAY TIME
  if (p.assign == 2) {                     // uníssono: (c) última nota, com redisparo
    pilha.poe(n);
    for (auto& v : vozes) dispara(v, n);
    return;
  }
  Voz* v = nullptr;
  if (p.assign == 0) {                     // POLY 1, rotativo (a)/(c)
    for (int j = 1; j <= NV; j++) { auto& c = vozes[(size_t) ((ultima + j) % NV)]; if (!c.gate) { v = &c; break; } }
  } else {                                 // POLY 2, não rotativo
    for (auto& c : vozes) if (!c.gate) { v = &c; break; }
  }
  if (!v) { v = &vozes[0]; for (auto& c : vozes) if (c.idade < v->idade) v = &c; }   // 7ª nota: rouba a mais antiga
  ultima = v->i; dispara(*v, n);
}
void Motor::dispara(Voz& v, int n) { v.nota = n; v.alvo = n; v.gate = true; v.ativa = true; v.fase = 1; v.idade = ++relogio; }
void Motor::notaOff(int n) {
  if (n < 0 || n > 127 || !conta[(size_t) n]) return;
  if (--conta[(size_t) n] > 0) return;
  if (pedalOn) { presas.poe(n); return; }
  solta(n);
}
void Motor::solta(int n) {
  auto larga = [&] { for (auto& v : vozes) if (v.gate && v.nota == n) { v.gate = false; v.fase = 3; } };
  if (p.assign == 2 || pilha.q) {
    pilha.tira(n);
    if (pilha.q) { const int m = pilha.v[(size_t) pilha.q - 1]; for (auto& v : vozes) if (v.gate) { v.nota = m; v.alvo = m; } }
    else larga();
  } else larga();
  if (std::none_of(vozes.begin(), vozes.end(), [](const Voz& v) { return v.gate; })) armado = true;
}
void Motor::seqOn(int n) { if (n < 0 || n > 127) return; notaOn(n); seq[(size_t) n]++; }
void Motor::seqOff(int n) { if (n < 0 || n > 127 || !seq[(size_t) n]) return; seq[(size_t) n]--; notaOff(n); }
void Motor::seqPara() { for (int n = 0; n < 128; n++) while (seq[(size_t) n]) seqOff(n); }
void Motor::pedal(bool v) {
  pedalOn = v;
  if (!v) { for (int i = 0; i < presas.q; i++) solta(presas.v[(size_t) i]); presas.q = 0; }
}
void Motor::panico() {
  conta.fill(0); seq.fill(0); presas.q = pilha.q = 0;
  for (auto& v : vozes) { if (v.gate) v.fase = 3; v.gate = false; }
  armado = true;
}

/* ---- laço do firmware: uma "fenda" por voz, seis fendas por laço ---- */
void Motor::passoGlobal() {
  auto& l = lfo; const int c = T.lfo[(size_t) p.lfoRate];
  if (l.sobe) { if (l.acc + c >= 0x2000) { l.acc = 0x1FFF; l.sobe = false; } else l.acc += c; }
  else if (c > l.acc) { l.acc = 0; l.sobe = true; l.neg = !l.neg; } else l.acc -= c;
  l.tri = (l.neg ? -1 : 1) * l.acc / 8191.0;
  if (l.emEspera) { l.espera += T.atk[(size_t) p.lfoDelay]; l.amp = 0; if (l.espera >= 0x4000) l.emEspera = false; }
  else if (l.amp < 1) { l.rampa += T_RAMPA[p.lfoDelay >> 4]; l.amp = l.rampa >= 0x10000 ? 1 : (l.rampa >> 8) / 255.0; }
}
void Motor::passoVoz(Voz& v) {
  const auto& l = lfo;
  // portamento: deslize linear em semitons (b)
  const int pc = p.portaOn ? T.porta[(size_t) p.porta] : 0;
  if (pc && v.afin != v.alvo) { const double d = pc / 256.0; v.afin = v.afin < v.alvo ? std::min(v.alvo, v.afin + d) : std::max(v.alvo, v.afin - d); }
  else v.afin = v.alvo;
  // DCO: relógio de 8 MHz dividido pelo RANGE e depois por um inteiro (a); o arredondamento é (c)
  const double semis = v.afin + (p.range - 1) * 12 + p.bend * p.bendDco * 12 + l.tri * 4 * std::min(1.0, T.dcoLfo[(size_t) p.dcoLfo] / 255.0 * l.amp + p.lfoTrig * p.bendLfo);
  const double clk = 1e6 * (1 << p.range), f = 440 * std::pow(2.0, (semis - 69) / 12);
  const double div = std::clamp(arred(clk / f), 2.0, 65536.0);
  v.inc = std::min(0.24, clk / div / fs2);
  // envelope de 14 bits (b)
  if (v.fase == 1) { v.env += T.atk[(size_t) p.envA]; if (v.env >= 0x3FFF) { v.env = 0x3FFF; v.fase = 2; } }
  else if (v.fase == 2) { const int s = p.envS << 7; v.env = v.env > s ? s + multFirmware(v.env - s, T.dec[(size_t) p.envD]) : s; }
  else if (v.fase == 3) { v.env = multFirmware(v.env, T.dec[(size_t) p.envR]); if (v.env <= 0) { v.env = 0; v.fase = 0; } }
  // CV do VCF em unidades do DAC de 14 bits (b): corte ± LFO ± bender ± envelope + teclado
  double cv = p.vcfFreq * 128 + l.tri * l.amp * (p.vcfLfo / 127.0) * 4047 + p.bend * p.bendVcf * 4064
    + (p.envNeg ? -1 : 1) * v.env * (p.vcfEnv * 2 / 256.0) + (v.afin - 60) * 96 * (p.vcfKybd * 2 / 256.0);
  cv = std::clamp(cv, 0.0, 16383.0);
  v.cutT = std::clamp(cv / 128 + VOZ_DESVIO[v.i], 0.0, 126.9);
  v.vcaT = p.vcaGate ? (v.gate ? 1.0 : 0.0) : (double) T.vca[(size_t) (v.env * 256.0 / 0x3FFF + 0.5)];
  const double larg = p.pwm / 127.0 * 0.45;                  // (a) 50 % a 95 %
  v.pwT = 0.5 + (p.pwmMan ? larg : larg * (1 + l.tri) / 2);  // (b) o LFO do PWM não passa pelo DELAY TIME
  if (!v.gate && v.fase == 0 && v.vca < 1e-5 && v.vcaT == 0 && !vivo) { v.ativa = false; v.vca = 0; v.z1 = v.z2 = v.z3 = v.z4 = 0; }
}

/* ---- uma voz, n amostras a 2x ---- */
void Motor::voz(Voz& v, float* buf, int ini, int n) {
  const double gS = gSerra, gP = gPulso, gB = gSub, gN = gRuido, res = k, comp = 1 + 0.458 * res, inc = v.inc, inc2 = 2 * inc;
  double ph = v.ph, sub = v.sub, z1 = v.z1, z2 = v.z2, z3 = v.z3, z4 = v.z4, cut = v.cut, vca = v.vca, pw = v.pw, g = v.g;
  const double cutT = v.cutT, vcaT = v.vcaT, pwT = v.pwT;
  for (int i = ini, fim = ini + n; i < fim; i++) {
    cut += aCut * (cutT - cut); vca += aVca * (vcaT - vca); pw += aCut * (pwT - pw);
    if ((i & 1) == 0) { const double x = cut * 16; const int j = (int) x; g = gTab[(size_t) j] + ((double) gTab[(size_t) j + 1] - gTab[(size_t) j]) * (x - j); }
    ph += inc; if (ph >= 1) { ph -= 1; sub = -sub; }
    // BLEP polinomial de 4 pontos: b corrige um degrau de altura 2 na passagem da fase por zero
    double b = 0;
    if (ph < inc2) b = blep(ph / inc); else if (ph > 1 - inc2) b = blep((ph - 1) / inc);
    double x = 0;
    if (gS != 0) x += gS * (2 * ph - 1 - b);
    if (gP != 0) {                       // (b) pulso: baixo no começo da rampa, alto até o reset
      const double lim = 1 - pw; double q = (ph < lim ? -1 : 1) - b, d = ph - lim; if (d < 0) d += 1;
      if (d < inc2) q += blep(d / inc); else if (d > 1 - inc2) q += blep((d - 1) / inc);
      x += gP * q;
    }
    if (gB != 0) x += gB * (ph > 0.5 ? sub - sub * b : sub + sub * b);
    x += (gN + 2e-5) * ruido[(size_t) i];   // ruído do DCO mais um resíduo térmico (c), que dá partida na auto-oscilação
    // VCF: quatro polos em cascata com realimentação resolvida sem atraso; a saturação fica na entrada (c)
    const double G = g / (1 + g), G2 = G * G;
    const double sig = (1 - G) * (G2 * G * z1 + G2 * z2 + G * z3 + z4);
    double u = (x * comp - res * sig) / (1 + res * G2 * G2) * SAT_VCF;
    u = std::clamp(u, -3.0, 3.0);
    u = u * (27 + u * u) / (27 + 9 * u * u) / SAT_VCF;
    double w = (u - z1) * G, y = w + z1; z1 = y + w;
    w = (y - z2) * G; y = w + z2; z2 = y + w;
    w = (y - z3) * G; y = w + z3; z3 = y + w;
    w = (y - z4) * G; y = w + z4; z4 = y + w + 1e-20;
    buf[i] = (float) (buf[i] + y * vca);
  }
  v.ph = ph; v.sub = sub; v.z1 = z1; v.z2 = z2; v.z3 = z3; v.z4 = z4; v.cut = cut; v.vca = vca; v.pw = pw; v.g = g;
}

void Motor::processa(float* L, float* R, int n) {
  for (int i = 0; i < n; i += MAX) bloco(L + i, R + i, std::min(MAX, n - i));
}

void Motor::bloco(float* L, float* R, int n) {
  std::fill_n(mix.begin(), n * OS, 0.0f);
  for (int i = 0; i < n;) {
    const int seg = std::min(n - i, std::max(1, (int) std::ceil(ateFenda)));
    for (int j = i * OS, f = (i + seg) * OS; j < f; j++) { semente = sorteia(semente); ruido[(size_t) j] = (float) (semente / 2147483648.0); }   // (a) uma única fonte de ruído
    for (auto& v : vozes) if (v.ativa || vivo) voz(v, mix.data(), i * OS, seg * OS);
    i += seg; ateFenda -= seg;
    if (ateFenda <= 0) {
      if (fenda == 0) passoGlobal();
      auto& v = vozes[(size_t) fenda]; if (v.ativa || vivo) passoVoz(v);
      fenda = (fenda + 1) % NV; ateFenda += lenFenda;
    }
  }
  // decimação 2:1
  int pos = hbPos;
  for (int j = 0; j < n; j++) {
    hbBuf[(size_t) pos] = mix[(size_t) (2 * j)]; hbBuf[(size_t) ((pos + 1) & 127)] = mix[(size_t) (2 * j + 1)]; pos = (pos + 2) & 127;
    const int c = pos - 1 - 29; double y = hbC * hbBuf[(size_t) (c & 127)];
    for (int q = 1; q < 30; q += 2) y += hb[(size_t) q] * ((double) hbBuf[(size_t) ((c - q) & 127)] + hbBuf[(size_t) ((c + q) & 127)]);
    mono[(size_t) j] = (float) (y * G_VOZ);
  }
  hbPos = pos;
  // HPF de 4 posições -> nível do patch -> chorus -> volume
  const double aH = aHp[(size_t) p.hpf], alvoCh = p.chorus ? 1 : 0, passoCh = 1 / (0.005 * fs), dPh = chHz / fs;
  auto filtra = [this](std::array<double, 2>& s, double e) { const double o = b0 * e + s[0]; s[0] = b1 * e - a1 * o + s[1]; s[1] = b2 * e - a2 * o; return o; };
  for (int j = 0; j < n; j++) {
    double x = mono[(size_t) j];
    dc += aDc * (x - dc); x -= dc;
    if (p.hpf == 0) { hpLp += aH * (x - hpLp); x = 1.176 * x + (3.35 - 1.176) * hpLp; }   // (b) reforço de graves
    else if (p.hpf > 1) { hpLp += aH * (x - hpLp); x -= hpLp; }                           // (b) 236 Hz ou 754 Hz, 1 polo
    x = std::clamp(x * gNivel, -1.89, 1.89);
    x = x / (1 + 0.28 * x * x);          // (c) saturação suave antes do chorus
    double l = x, r = x;
    if (chMix > 0 || alvoCh > 0) {
      chMix += chMix < alvoCh ? std::min(passoCh, alvoCh - chMix) : -std::min(passoCh, chMix - alvoCh);
      sementeCh = sorteia(sementeCh);
      chBuf[(size_t) chPos] = (float) filtra(bqE, x + CH_RUIDO * 1.732 * sementeCh / 2147483648.0);   // (c) chiado do BBD
      chFase += dPh; if (chFase >= 1) chFase -= 1;
      const double tri = 4 * std::abs(chFase - 0.5) - 1;
      const double wl = filtra(bqL, le((CH_CENTRO + CH_PROF * tri) * fs)), wr = filtra(bqR, le((CH_CENTRO - CH_PROF * tri) * fs));
      chPos = (chPos + 1) & 2047;
      const double d = 1 - chMix * (1 - CH_DIR);
      l = x * d + wl * CH_ATR * chMix; r = x * d + wr * CH_ATR * chMix;
    }
    L[j] = (float) limitador(l * gVol); R[j] = (float) limitador(r * gVol);
  }
}
double Motor::le(double d) const {       // leitura da linha de atraso com interpolação cúbica (Hermite)
  const double x = chPos - d; const int i = (int) std::floor(x); const double f = x - i;
  const double a = chBuf[(size_t) ((i - 1) & 2047)], b = chBuf[(size_t) (i & 2047)], c = chBuf[(size_t) ((i + 1) & 2047)], e = chBuf[(size_t) ((i + 2) & 2047)];
  return b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
}

}  // namespace m106
