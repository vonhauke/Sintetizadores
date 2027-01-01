// Processador sem janela: kit de exemplo, MIDI, sequenciador preso ao Live, amostras e segmentos salvos no projeto.
#include "../../comum/testes/estado.h"
#include "../plugin/Processador.h"
#include "BinaryData.h"
struct Live : juce::AudioPlayHead {                        // o transporte do Live
  double ppq = 0; bool toca = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm(120.0); p.setPpqPosition(ppq); p.setIsPlaying(toca); return p; }
};
static double energia(comum::Base& p, Live& l, double s) { juce::AudioBuffer<float> b(2, 480); juce::MidiBuffer m; double e = 0; for (int i = 0; i < (int) (s * 100); i++) { b.clear(); p.processBlock(b, m); if (l.toca) l.ppq += 0.02; e += (double) b.getRMSLevel(0, 0, 480); } return e; }
int main() {
  const juce::ScopedJuceInitialiser_GUI ini; Live l;
  Processador a; a.setPlayHead(&l); prepara(a);
  const auto kit = juce::JSON::parse(juce::String::fromUTF8(Painel::kit_json, Painel::kit_jsonSize)); OK(kit["sons"].size() == 9);
  for (int i = 0; i < 9; i++) { const auto k = "s" + juce::String(i + 1); for (const char* c : {"val", "modo", "canal"}) OK(juce::roundToInt(le(a, (k + c).toRawUTF8())) == (int) kit["sons"][i][c]); }
  // MIDI: 36 a 67, com velocidade; parado o sequenciador não toca
  OK(energia(a, l, 0.5) < 1e-9); juce::AudioBuffer<float> b(2, 480); auto pico = [&](int n, float v) { auto m = notaOn(n, v); float p = 0; for (int i = 0; i < 60; i++) { a.processBlock(b, m); m.clear(); p = juce::jmax(p, b.getMagnitude(0, 480)); } return p; };
  const float forte = pico(36, 1.0f); OK(forte > 0.1f); OK(pico(36, 0.3f) < 0.5f * forte); poe(a, "dyn", 0); OK(std::abs(pico(36, 0.3f) - forte) < 0.1f * forte); OK(pico(50, 1.0f) < 1e-6f); OK(pico(20, 1.0f) < 1e-6f);
  // Play do Live
  l.toca = true; OK(energia(a, l, 2) > 1); poe(a, "run", 0); energia(a, l, 1); OK(energia(a, l, 1) < 1e-4); poe(a, "run", 1); energia(a, l, 0.02);
  juce::DynamicObject t; OK(a.noTique(t)); OK((int) t.getProperty("toca") == 1); OK(std::abs((double) t.getProperty("bpm") - 120) < 1e-6);
  // gravar com o Live tocando: a nota volta para o painel
  auto msg = [&](const char* j) { a.mensagem(juce::JSON::parse(j)); }; msg(R"({"t":"rec","on":1})"); energia(a, l, 0.02); msg(R"({"t":"toca","i":5,"vel":31,"tune":-1})"); energia(a, l, 0.02); juce::DynamicObject g; a.noTique(g); OK(g.getProperty("gravou").size() == 1 && (int) g.getProperty("gravou")[0][2] == 5); a.janelaFechou(); energia(a, l, 0.02); msg(R"({"t":"toca","i":5})"); energia(a, l, 0.02); juce::DynamicObject g2; a.noTique(g2); OK(!g2.hasProperty("gravou"));
  // segmento vazio cala o sequenciador; amostra do usuário entra no lugar do kit
  a.guardaEstado(R"({"songMode":false,"seg":3,"ordem":[3],"segs":{"3":{"comp":1,"num":4,"den":4,"swing":0,"evs":[]}},"sons":[{"ini":0,"fim":0}]})"); energia(a, l, 2); OK(energia(a, l, 1) < 1e-6);
  a.guardaEstado(R"({"songMode":false,"ordem":[3],"segs":{"3":{"comp":1,"num":4,"den":4,"swing":0,"evs":[[0,20,31,-1],[48,20,31,-1]]}}})"); OK(energia(a, l, 2) < 1e-6);
  std::vector<int16_t> onda(8000); for (size_t i = 0; i < onda.size(); i++) onda[i] = (i / 30) % 2 ? 1500 : -1500;
  a.guardaMemorias("{\"sons\":[{\"i\":20,\"d\":\"" + juce::Base64::toBase64(onda.data(), onda.size() * 2) + "\"}]}"); OK(energia(a, l, 2) > 1); OK(pico(36, 1.0f) < 1.0f);
  for (auto [k, v] : Valores{{"s1nivel", 3}, {"s32canal", 0}, {"s21modo", 1}, {"mixVol", 4.3f}, {"ac", 8}, {"solo", 8}, {"cru", 1}}) poe(a, k, v);
  poe(a, "solo", 0); Processador c; idaEVolta(a, c); c.setPlayHead(&l); prepara(c); l.ppq = 0; OK(energia(c, l, 2) > 0.1);
  for (const char* ruim : {"{quebrado", R"({"segs":5,"ordem":"x","sons":3})", R"({"ordem":[1e9,-4],"segs":{"99":{"comp":"a","num":-3,"den":7,"evs":[[1],[1e9,900,-5,77],"z"]}}})", R"({"songMode":true,"ordem":[]})"}) { c.guardaEstado(ruim); c.guardaMemorias(ruim); energia(c, l, 1); }
  Processador vazio, d; idaEVolta(vazio, d);
  a.setPlayHead(nullptr); c.setPlayHead(nullptr); return fimDoTeste("estado");
}
