#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>

#include "Execucao.h"

class Processador : public juce::AudioProcessor {
 public:
  Processador();

  void prepareToPlay(double, int) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  using AudioProcessor::processBlock;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "Monza 106"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 12.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;

  // ---- usados pelo editor (thread de mensagens) ----
  juce::AudioProcessorValueTreeState apvts;
  static const juce::StringArray& ids();                   // na ordem de crus()
  float cru(int i) const { return crus[(size_t) i]->load(); }

  struct Evento { enum Tipo { on, off, pedal, bend, trig, panico } tipo; float v; };
  void envia(Evento e);                                    // teclado e alavanca da tela
  void guardaEstado(const juce::String& json);             // sequência, memória escolhida, canal MIDI
  void guardaMemorias(const juce::String& json);           // as 128 memórias
  juce::String estado() const { const juce::ScopedLock l(trava); return estadoJson; }
  juce::String memorias() const { const juce::ScopedLock l(trava); return memoriasJson; }

  std::atomic<int> versaoEstado{0};                        // sobe quando um projeto é carregado
  std::atomic<int> passoAtual{-1}, larguraJanela{1155};
  std::atomic<float> bpmHost{0};                           // 0 = o host não informa andamento
  std::array<std::atomic<juce::uint64>, 2> soando{};

 private:
  static juce::AudioProcessorValueTreeState::ParameterLayout leiaute();
  void leEstado(const juce::String& json);
  void aplicaParametros();
  void aplicaMidi(const juce::MidiMessage&);

  m106::Motor motor; m106::Execucao exec{motor};
  static constexpr int NP = 33;
  std::array<std::atomic<float>*, NP> crus{};
  std::array<float, NP> aplicados{};
  std::array<std::atomic<int>, 16> passos{};
  std::atomic<int> canal{0}; std::atomic<float> bpmPainel{120};
  std::atomic<bool> carregado{false};

  juce::AbstractFifo fila{512}; std::array<Evento, 512> eventos{};
  juce::CriticalSection trava; juce::String estadoJson, memoriasJson;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processador)
};
