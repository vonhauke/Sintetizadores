#pragma once
#include <juce_gui_extra/juce_gui_extra.h>

#include <set>

#include "Processador.h"

// Janela do plugin: mostra o painel web (dados embutidos no plugin, sem internet) e troca mensagens com ele.
class Editor : public juce::AudioProcessorEditor, private juce::Timer {
 public:
  explicit Editor(Processador&);
  ~Editor() override;
  void resized() override;
  void paint(juce::Graphics&) override;

 private:
  static constexpr int LARGURA = 1650, ALTURA = 1006;      // o tamanho em que gera-painel.mjs desenha
  void timerCallback() override;
  void recebe(const juce::var& m);
  void fimDosGestos();
  void manda(juce::DynamicObject* o);
  void mandaTudo();
  static juce::WebBrowserComponent::Options opcoes(Editor&);

  Processador& proc;
  std::unique_ptr<juce::WebBrowserComponent> web;
  juce::StringArray nomes;                                 // parâmetros que a página conhece
  std::vector<float> enviados;                             // último valor que a página tem
  std::set<juce::RangedAudioParameter*> gestos;
  std::unique_ptr<juce::FileChooser> arquivo;
  bool pronta = false; int versao = 0, passo = -2; float bpm = -1; std::array<juce::uint64, 2> acesas{};
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Editor)
};
