// Processador sem janela: valores iniciais, MIDI, sequenciador preso ao Live, batidas, mute e projeto salvo.
#include "../../comum/testes/estado.h"
#include "../plugin/Processador.h"
struct Live : juce::AudioPlayHead {                        // o transporte do Live
  double ppq = 0; bool toca = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm(120.0); p.setPpqPosition(ppq); p.setIsPlaying(toca); return p; }
};
static double energia(comum::Base& p, Live& l, double s, juce::MidiBuffer m = {}) { juce::AudioBuffer<float> b(2, 480); double e = 0; for (int i = 0; i < (int) (s * 100); i++) { b.clear(); p.processBlock(b, m); m.clear(); if (l.toca) l.ppq += 0.02; e += (double) b.getRMSLevel(0, 0, 480); } return e; }
int main() {
  const juce::ScopedJuceInitialiser_GUI ini; Live l;
  const auto todos = std::make_unique<std::array<Processador, 4>>(); auto& [a, c, vazio, d] = *todos;   // fora da pilha: cada um tem 400 KB, e o Windows só dá 1 MB
  a.setPlayHead(&l); prepara(a); OK(a.ficha.defs.size() == 220);
  for (auto& d : a.ficha.defs) { OK(juce::CharPointer_UTF8::isValidString(d.nome, 200)); OK(d.padrao >= d.min && d.padrao <= d.max); }
  OK(energia(a, l, 0.5) < 1e-9); OK(energia(a, l, 0.5, notaOn(36)) > 0.1); OK(energia(a, l, 0.2, notaOn(60)) < 1); energia(a, l, 3);
  // Play do Live: a batida toca, o painel recebe o passo; Passos desligados cala
  l.toca = true; OK(energia(a, l, 2) > 1); juce::DynamicObject t; OK(a.noTique(t)); OK((int) t.getProperty("toca") == 1); OK(t.hasProperty("passo")); OK(std::abs((double) t.getProperty("bpm") - 120) < 1e-6); OK(!a.noTique(t));
  poe(a, "run", 0); energia(a, l, 3); OK(energia(a, l, 1) < 1e-4); a.mensagem(juce::JSON::parse(R"({"t":"toca","i":1})")); OK(energia(a, l, 0.3) > 0.1); poe(a, "run", 1);
  // batida do usuário, mute e solo
  a.guardaEstado(R"({"m808":{"bd":[0,0,0],"sd":[0,0,0],"ch":[0,0,0],"oh":[0,0,0]}})"); energia(a, l, 4); OK(energia(a, l, 2) < 1e-4);
  a.guardaEstado(R"({"m808":{"bd":[1,1,0],"sd":[0,0,0],"ch":[0,0,0],"oh":[0,0,0]}})"); OK(energia(a, l, 2) < 1e-4); a.guardaEstado(R"({"m808":{"bd":[1,1,1],"sd":[257,0,0]}})"); OK(energia(a, l, 2) > 0.1); OK(a.motor.ouve[0] == 1); OK(a.motor.passos[0][1] == 257); OK(a.motor.passos[1][0] == 4369);
  // cada parâmetro chega ao seu controle
  for (auto [k, v] : Valores{{"maquina", 3}, {"swing", 33}, {"v707_rd_bits", 5}, {"v808_bd_start", 77}, {"v909_cr_level", 0}, {"v606_cy_bright", 4321}}) poe(a, k, v);
  energia(a, l, 0.02); OK(a.motor.maquina == 3); OK(perto(a.motor.swing, .33, 1e-6)); OK(perto(a.motor.val[3][14][bt::BITS], 5, 1e-6)); OK(perto(a.motor.val[0][0][bt::START], 77, 1e-6)); OK(perto(a.motor.val[1][9][bt::LEVEL], 0, 1e-6)); OK(perto(a.motor.val[2][6][bt::BRIGHT], 4321, 1e-6));
  idaEVolta(a, c); c.setPlayHead(&l); prepara(c); OK(energia(c, l, 2) > 0.1); OK(c.motor.ouve[0] == 1);
  for (const char* ruim : {"{quebrado", R"({"m808":5})", R"({"m808":{"bd":["a",{},[]],"sd":[1e9,2],"ch":[-1,-1,-1]}})"}) { c.guardaEstado(ruim); energia(c, l, 1); }
  idaEVolta(vazio, d);
  a.setPlayHead(nullptr); c.setPlayHead(nullptr); return fimDoTeste("estado");
}
