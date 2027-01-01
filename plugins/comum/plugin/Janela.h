#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <set>

#include "Base.h"

namespace comum {

// Janela do plugin: mostra o painel web (dados embutidos no plugin, sem internet) e troca mensagens com ele.
class Janela : public juce::AudioProcessorEditor, private juce::Timer {
 public:
  explicit Janela(Base&);
  ~Janela() override;
  void resized() override;
  void paint(juce::Graphics&) override;

 private:
  int alturaPara(int l) const { return juce::roundToInt(l * (double) proc.ficha.altura / proc.ficha.largura); }
  void timerCallback() override;
  void recebe(const juce::var& m);
  void fimDosGestos();
  void manda(juce::DynamicObject* o);
  void mandaTudo();
  void mandaAudio(const juce::File&);
  static juce::WebBrowserComponent::Options opcoes(Janela&);

  Base& proc;
  std::unique_ptr<juce::WebBrowserComponent> web;
  juce::StringArray nomes;                                 // parâmetros que a página conhece
  std::vector<float> enviados;                             // último valor que a página tem
  std::set<juce::RangedAudioParameter*> gestos;
  std::unique_ptr<juce::FileChooser> arquivo;
  bool pronta = false; int versao = 0, luzes = -1; std::array<juce::uint64, 2> acesas{};
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Janela)
};

}  // namespace comum
