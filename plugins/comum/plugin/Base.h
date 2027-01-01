// Parte comum dos plugins: parâmetros, projeto salvo, fila do painel para o áudio e divisão do bloco pelos eventos MIDI.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <vector>

namespace comum {

// dezena e centesima são contínuos com esse passo, e livre não tem passo; opcoes usa os nomes separados por "|"
enum class Tipo { inteiro, dezena, centesima, livre, opcoes, chave };
// O id é o nome que a página usa. Mudar um id ou a ordem das opções quebra projetos salvos.
struct Def { const char* id; const char* nome; Tipo tipo; float min, max, padrao; const char* opcoes = ""; };

struct Ficha {                                             // o que distingue um plugin do outro
  const char* nome; const char* etiqueta;                  // a etiqueta identifica o projeto salvo: nunca mudar
  std::vector<Def> defs;
  int largura, altura;                                     // o tamanho em que o painel é desenhado
  double cauda;                                            // segundos de som depois da última nota
};

class Base : public juce::AudioProcessor {
 public:
  explicit Base(const Ficha&);

  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  using AudioProcessor::processBlock;
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return ficha.nome; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return ficha.cauda; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;

  // ---- usados pela janela (thread de mensagens) ----
  const Ficha ficha;
  juce::AudioProcessorValueTreeState apvts;
  float valor(int i) const { return crus[(size_t) i]->load(); }
  struct Evento { int tipo; float v; int vel = 100, extra = 0; };
  enum { on, off, panico, primeiroLivre };                 // tipos comuns; cada plugin continua a partir de primeiroLivre
  void envia(Evento);
  virtual void mensagem(const juce::var&) {}               // o que a página manda e a janela não conhece
  virtual void janelaFechou() {}
  virtual bool noTique(juce::DynamicObject&) { return false; }   // 30 vezes por segundo: o que mais mandar à página; true se pôs algo
  void guardaEstado(const juce::String& json);             // o que a página guarda além dos controles
  void guardaMemorias(const juce::String& json);
  juce::String estado() const { const juce::ScopedLock l(trava); return estadoJson; }
  juce::String memorias() const { const juce::ScopedLock l(trava); return memoriasJson; }
  int larguraMin() const { return juce::roundToInt(ficha.largura * 0.4); }
  int larguraMax() const { return juce::roundToInt(ficha.largura * 1.2); }
  std::atomic<int> versaoEstado{0};                        // sobe quando um projeto é carregado
  std::atomic<int> larguraJanela;
  std::array<std::atomic<juce::uint64>, 2> soando{};       // teclas acesas
  std::atomic<int> luzes{0};                               // LEDs do painel, um bit cada

 protected:
  struct { bool tocando = false; double bpm = 120, ppq = 0; } tempo;   // o Live no começo de cada rende(); ppq em semínimas
  // thread de áudio
  virtual void parametro(int i, float v) = 0;              // só quando muda; i segue a ordem de ficha.defs
  virtual void depoisDosParametros() {}                    // uma vez por bloco com mudança
  virtual void evento(const Evento&) = 0;
  virtual void midi(const juce::MidiMessage&) = 0;
  virtual void rende(float* L, float* R, int n) = 0;
  virtual bool teclaSoando(int n) const = 0;
  // thread de mensagens
  virtual void leEstado(const juce::var&) {}
  virtual void leMemorias(const juce::String&) {}
  virtual void depoisDeCarregar() {}

 private:
  std::vector<std::atomic<float>*> crus; std::vector<float> aplicados;
  juce::AbstractFifo fila{512}; std::array<Evento, 512> eventos{};
  juce::CriticalSection trava; juce::String estadoJson, memoriasJson;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Base)
};

}  // namespace comum
