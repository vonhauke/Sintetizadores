#include "Processador.h"

#include <deque>
#include <string>

#include "BinaryData.h"

using comum::Def; using comum::Tipo;
namespace { constexpr int AC[9] = {24, 16, 12, 8, 6, 4, 3, 2, 1}, METRO[9] = {0, 24, 16, 12, 8, 6, 4, 3, 2}; enum { toca = comum::Base::primeiroLivre, repete, naoRepete, apaga, naoApaga, rec, cala, solta }; }

static comum::Ficha ficha1200() {
  static std::deque<std::string> textos;                   // a Ficha guarda só ponteiros, que valem para todas as cópias do plugin
  const auto txt = [](std::string s) { textos.push_back(std::move(s)); return textos.back().c_str(); };
  std::vector<Def> d;
  // o kit de exemplo, gerado por fórmulas na página: val, modo e canal dos 9 primeiros sons
  constexpr int KIT[9][3] = {{16, 0, 0}, {16, 0, 4}, {14, 1, 6}, {24, 1, 6}, {16, 0, 2}, {16, 0, 5}, {16, 0, 3}, {28, 1, 7}, {16, 0, 1}};
  for (int i = 0; i < sp::NS; i++) {
    const std::string n = std::string(1, (char) ('A' + i / 8)) + std::to_string(i % 8 + 1), k = "s" + std::to_string(i + 1); const bool kit = i < 9;
    d.push_back({txt(k + "nivel"), txt(n + " Mix"), Tipo::inteiro, 0, 31, 24}); d.push_back({txt(k + "val"), txt(n + " Tune/Decay"), Tipo::inteiro, 0, 31, (float) (kit ? KIT[i][0] : 16)});
    d.push_back({txt(k + "modo"), txt(n + " Mode"), Tipo::opcoes, 0, 1, (float) (kit ? KIT[i][1] : 0), "Tuned|Decayed"}); d.push_back({txt(k + "canal"), txt(n + " Channel"), Tipo::opcoes, 0, 7, (float) (kit ? KIT[i][2] : i % 8), "1|2|3|4|5|6|7|8"});
  }
  for (const Def& x : std::initializer_list<Def>{{"mixVol", "Mix Volume", Tipo::dezena, 0, 10, 8}, {"metVol", "Metronome Volume", Tipo::dezena, 0, 10, 5}, {"ac", "Auto Correct", Tipo::opcoes, 0, 8, 4, "1/4|1/4t|1/8|1/8t|1/16|1/16t|1/32|1/32t|HiRes"},
    {"metro", "Metronome", Tipo::opcoes, 0, 8, 1, "Off|1/4|1/4t|1/8|1/8t|1/16|1/16t|1/32|1/32t"}, {"aloc", "Dynamic Allocation", Tipo::chave, 0, 1, 0}, {"solo", "Output", Tipo::opcoes, 0, 8, 0, "Mix|1|2|3|4|5|6|7|8"}, {"cru", "No Filters", Tipo::chave, 0, 1, 0},
    {"dyn", "Dynamic Buttons", Tipo::chave, 0, 1, 1}, {"run", "Sequencer Run", Tipo::chave, 0, 1, 1}}) d.push_back(x);
  return {"Monza 1200", "Monza1200", d, 1200, 1058, 3.0};
}

Processador::Processador() : Base([]() -> const comum::Ficha& { static const comum::Ficha f = ficha1200(); return f; }()) { leMemorias({}); leEstado({}); }
void Processador::prepareToPlay(double taxa, int) { motor.prepara(taxa); }

void Processador::parametro(int i, float v) {
  const int n = juce::roundToInt(v);
  if (i < 4 * sp::NS) { auto& p = motor.par[(size_t) (i / 4)]; (i % 4 == 0 ? p.nivel : i % 4 == 1 ? p.val : i % 4 == 2 ? p.modo : p.canal) = n; return; }
  switch (i - 4 * sp::NS) {
    case 0: motor.mixVol = (double) v / 10; break; case 1: motor.metVol = (double) v / 10; break; case 2: motor.ac = AC[n]; break; case 3: motor.metro = METRO[n]; break;
    case 4: motor.aloc = n; break; case 5: motor.solo = n - 1; break; case 6: motor.cru = n; break; case 7: dyn = n != 0; break; default: run = n != 0; break;
  }
}
void Processador::evento(const Evento& e) {
  const int i = (int) e.v;
  switch (e.tipo) {
    case toca: motor.toca(i, e.vel, e.extra, true); break;
    case repete: motor.repete(i, e.vel, e.extra, true); break; case naoRepete: motor.repete(i, 0, e.extra, false); break;
    case apaga: motor.apaga(i, true); break; case naoApaga: motor.apaga(i, false); break;
    case rec: motor.rec = i != 0; break; case cala: case panico: motor.cala(); motor.soltaPads(); break;
    case solta: motor.soltaPads(); break;
    default: break;
  }
}
// Notas 36 a 67 tocam os 32 sons, como na página. Sem DYNAMIC BUTTONS a velocidade não conta.
void Processador::midi(const juce::MidiMessage& m) {
  const int i = m.getNoteNumber() - 36;
  if (m.isNoteOn()) { if (i >= 0 && i < sp::NS) motor.toca(i, dyn ? juce::jlimit(1, 31, juce::roundToInt(m.getVelocity() * 31 / 127.0)) : 31, -1, true); }
  else if (m.isController() && (m.getControllerNumber() == 120 || m.getControllerNumber() >= 123)) motor.cala();
}
void Processador::rende(float* L, float* R, int n) {
  banco.pega([this](const sp::Banco& b) { motor.poeBanco(&b); }); programa.pega([this](const sp::Programa& p) { motor.poePrograma(&p); });
  motor.relogio(run && tempo.tocando, tempo.ppq * 24, tempo.bpm * 24 / (60 * getSampleRate()));
  motor.processa(L, R, n);
  int k = 0; fila.write(motor.ns).forEach([&](int i) { gravadas[(size_t) i] = motor.saida[(size_t) k++]; }); motor.ns = 0;
  pulso = motor.pulso(); parte = motor.parte(); tocando = run && tempo.tocando; bpm = (float) tempo.bpm;
}

void Processador::janelaFechou() { envia({rec, 0}); envia({solta, 0}); }
bool Processador::noTique(juce::DynamicObject& o) {
  bool algo = false; const auto muda = [&](auto& visto, auto agora, const char* k) { if (juce::exactlyEqual((double) visto, (double) agora)) return; visto = agora; o.setProperty(k, agora); algo = true; };
  muda(tocandoVisto, (int) tocando.load(), "toca"); muda(bpmVisto, bpm.load(), "bpm");
  if (tocando) { muda(pulsoVisto, pulso.load() / 6 * 6, "pulso"); muda(parteVista, parte.load(), "parte"); }
  juce::Array<juce::var> l; fila.read(fila.getNumReady()).forEach([&](int i) { const auto& g = gravadas[(size_t) i]; l.add(juce::Array<juce::var>{g.apaga, g.t, g.som, g.vel, g.tune}); });
  if (!l.isEmpty()) { o.setProperty("gravou", l); algo = true; }
  return algo;
}
void Processador::mensagem(const juce::var& m) {
  const auto t = m.getProperty("t", {}).toString(); const auto num = [&](const char* k, int padrao) { return (int) m.getProperty(k, padrao); }; const bool liga = num("on", 0) != 0;
  const int i = num("i", 0), vel = juce::jlimit(1, 31, num("vel", 31)), tune = juce::jlimit(-1, 31, num("tune", -1));
  if (t == "toca") envia({toca, (float) i, vel, tune}); else if (t == "rep") envia({liga ? repete : naoRepete, (float) i, vel, tune});
  else if (t == "apg") envia({liga ? apaga : naoApaga, (float) i}); else if (t == "rec") envia({rec, liga ? 1.0f : 0.0f}); else if (t == "cala") envia({cala, 0});
  else if (t == "pronto2") { tocandoVisto = pulsoVisto = parteVista = -1; bpmVisto = 0; }   // janela nova: mandar tudo de novo
}

// O texto é o que a página guarda: {segs: {n: {comp, num, den, swing, evs}}, ordem: [n...], songMode, sons: [{ini, fim}]}. Sem texto, a batida de exemplo.
void Processador::leEstado(const juce::var& v) {
  const auto kit = juce::JSON::parse(juce::String::fromUTF8(Painel::kit_json, Painel::kit_jsonSize)); const bool tem = v.isObject();
  const juce::var fonte = tem ? v : kit.getProperty("estado", {}); sp::Programa p; p.song = (bool) fonte.getProperty("songMode", false);
  const auto num = [](const juce::var& x, const char* k, int a, int b, int padrao) { const auto q = x.getProperty(k, padrao); return q.isInt() || q.isInt64() || q.isDouble() ? juce::jlimit(a, b, (int) q) : padrao; };
  std::array<int, 100> onde; onde.fill(-1); const auto segs = fonte.getProperty("segs", {}); int notas = 0;
  const auto usa = [&](int n) {
    if (onde[(size_t) n] >= 0) return onde[(size_t) n];
    const auto s = segs.getProperty(juce::Identifier(juce::String(n)), {}); const int den = num(s, "den", 4, 32, 4); std::vector<sp::Ev> evs; const int comp = num(s, "comp", 1, 99, 2), q = num(s, "num", 1, 99, 4), d = den == 8 || den == 16 || den == 32 ? den : 4, total = comp * q * 96 / d;
    if (const auto* l = s.getProperty("evs", {}).getArray()) for (auto& e : *l) if (e.size() == 4 && notas++ < 5000) evs.push_back({juce::jlimit(0, total - 1, (int) e[0]), juce::jlimit(0, sp::NS - 1, (int) e[1]), juce::jlimit(1, 31, (int) e[2]), juce::jlimit(-1, 31, (int) e[3])});
    p.segs.push_back(sp::fazSeg(comp, q, d, 12 + num(s, "swing", 0, 5, 0), std::move(evs))); return onde[(size_t) n] = (int) p.segs.size() - 1;
  };
  if (const auto* l = fonte.getProperty("ordem", {}).getArray()) for (int i = 0; i < juce::jmin(999, l->size()); i++) p.ordem.push_back(usa(juce::jlimit(0, 99, (int) (*l)[i])));
  if (p.ordem.empty() && !p.song) p.ordem.push_back(usa(num(fonte, "seg", 0, 99, 0)));
  if (const auto* l = fonte.getProperty("sons", {}).getArray()) for (int i = 0; i < juce::jmin(sp::NS, l->size()); i++) p.corte[(size_t) i] = {num((*l)[i], "ini", 0, sp::ZONA, 0), num((*l)[i], "fim", 0, sp::ZONA, 0)};
  programa.poe(std::move(p));
}
// {sons: [{i, d}]}: d = amostras de 16 bits em base64. Sem texto, o kit de exemplo.
void Processador::leMemorias(const juce::String& json) {
  auto v = juce::JSON::parse(json); if (!v.getProperty("sons", {}).isArray()) v = juce::JSON::parse(juce::String::fromUTF8(Painel::kit_json, Painel::kit_jsonSize));
  sp::Banco b;
  if (const auto* l = v.getProperty("sons", {}).getArray()) for (auto& s : *l) {
    const int i = (int) s.getProperty("i", -1); if (i < 0 || i >= sp::NS) continue;
    juce::MemoryOutputStream m; if (!juce::Base64::convertFromBase64(m, s.getProperty("d", {}).toString()) || m.getDataSize() < 2) continue;
    const auto* q = static_cast<const juce::uint8*>(m.getData()); auto d = std::make_shared<std::vector<int16_t>>(juce::jmin(m.getDataSize() / 2, (size_t) sp::ZONA));
    for (size_t k = 0; k < d->size(); k++) (*d)[k] = (int16_t) juce::jlimit(-2048, 2047, (int) (int16_t) juce::ByteOrder::littleEndianShort(q + 2 * k));
    auto& velho = ultimo.som[(size_t) i]; if (velho && *velho == *d) b.som[(size_t) i] = velho; else b.som[(size_t) i] = std::move(d);   // o que não mudou continua tocando
  }
  ultimo = b; banco.poe(std::move(b));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processador(); }
