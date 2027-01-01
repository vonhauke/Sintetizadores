#include "Base.h"

#include <limits>

#include "Janela.h"

namespace comum {

static juce::AudioProcessorValueTreeState::ParameterLayout leiaute(const std::vector<Def>& defs) {
  juce::AudioProcessorValueTreeState::ParameterLayout l;
  for (auto& d : defs) {
    const juce::ParameterID id{d.id, 1}; const juce::String nome(juce::String::fromUTF8(d.nome));
    switch (d.tipo) {
      case Tipo::inteiro: l.add(std::make_unique<juce::AudioParameterInt>(id, nome, (int) d.min, (int) d.max, (int) d.padrao)); break;
      case Tipo::dezena: case Tipo::centesima: case Tipo::livre: {
        const int casas = d.tipo == Tipo::dezena ? 1 : d.tipo == Tipo::centesima ? 2 : 3; const float passo = casas == 1 ? 0.1f : casas == 2 ? 0.01f : 0.0f;
        l.add(std::make_unique<juce::AudioParameterFloat>(id, nome, juce::NormalisableRange<float>(d.min, d.max, passo), d.padrao,
          juce::AudioParameterFloatAttributes().withStringFromValueFunction([casas](float v, int) { return juce::String(v, casas); }))); break;
      }
      case Tipo::opcoes: l.add(std::make_unique<juce::AudioParameterChoice>(id, nome, juce::StringArray::fromTokens(juce::String::fromUTF8(d.opcoes), "|", ""), (int) d.padrao)); break;
      case Tipo::chave: l.add(std::make_unique<juce::AudioParameterBool>(id, nome, d.padrao > 0.5f)); break;
    }
  }
  return l;
}

Base::Base(const Ficha& f)
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      ficha(f), apvts(*this, nullptr, f.etiqueta, leiaute(f.defs)), larguraJanela(juce::roundToInt(f.largura * juce::jmin(0.7, 720.0 / f.altura, 1300.0 / f.largura)))  {   // 1300: cabe na tela de um notebook
  for (auto& d : ficha.defs) crus.push_back(apvts.getRawParameterValue(d.id));
  aplicados.assign(crus.size(), std::numeric_limits<float>::quiet_NaN());
}

void Base::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& mensagens) {
  const juce::ScopedNoDenormals semDenormais;
  bool mudou = false;
  for (size_t i = 0; i < crus.size(); i++) {
    const float v = crus[i]->load();
    if (juce::exactlyEqual(v, aplicados[i])) continue;
    aplicados[i] = v; mudou = true; parametro((int) i, v);
  }
  if (mudou) depoisDosParametros();
  fila.read(fila.getNumReady()).forEach([this](int i) { evento(eventos[(size_t) i]); });

  tempo.tocando = false;
  if (auto* t = getPlayHead()) if (const auto pos = t->getPosition()) {
    tempo.bpm = pos->getBpm().orFallback(120.0); tempo.ppq = pos->getPpqPosition().orFallback(0.0); tempo.tocando = pos->getIsPlaying() && pos->getPpqPosition().hasValue();
  }

  const int n = buf.getNumSamples();
  float* L = buf.getWritePointer(0); float* R = buf.getWritePointer(1); int i = 0;
  auto ate = [&](int fim) { if (fim > i) { rende(L + i, R + i, fim - i); tempo.ppq += (fim - i) * tempo.bpm / (60 * getSampleRate()); i = fim; } };
  for (const auto m : mensagens) { ate(juce::jlimit(i, n, m.samplePosition)); midi(m.getMessage()); }
  ate(n);
  for (int b = 0; b < 2; b++) { juce::uint64 x = 0; for (int j = 0; j < 64; j++) if (teclaSoando(b * 64 + j)) x |= (juce::uint64) 1 << j; soando[(size_t) b] = x; }
}

void Base::envia(Evento e) { fila.write(1).forEach([&](int i) { eventos[(size_t) i] = e; }); }

void Base::guardaEstado(const juce::String& json) {
  { const juce::ScopedLock l(trava); if (json == estadoJson) return; estadoJson = json; }
  leEstado(juce::JSON::parse(json)); updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
}
void Base::guardaMemorias(const juce::String& json) {
  { const juce::ScopedLock l(trava); if (json == memoriasJson) return; memoriasJson = json; }
  leMemorias(json);
  updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
}
void Base::getStateInformation(juce::MemoryBlock& saida) {
  auto s = apvts.copyState();
  s.setProperty("versao", 1, nullptr); s.setProperty("estado", estado(), nullptr); s.setProperty("memorias", memorias(), nullptr); s.setProperty("largura", larguraJanela.load(), nullptr);
  if (const auto x = s.createXml()) copyXmlToBinary(*x, saida);
}
void Base::setStateInformation(const void* dados, int tam) {
  const auto x = getXmlFromBinary(dados, tam);
  if (x == nullptr || !x->hasTagName(apvts.state.getType())) return;
  const auto s = juce::ValueTree::fromXml(*x);
  apvts.replaceState(s);
  const auto e = s.getProperty("estado").toString(), mem = s.getProperty("memorias").toString();
  { const juce::ScopedLock l(trava); estadoJson = e; memoriasJson = mem; }
  leMemorias(mem);
  leEstado(juce::JSON::parse(e));
  larguraJanela = juce::jlimit(larguraMin(), larguraMax(), (int) s.getProperty("largura", larguraJanela.load()));
  depoisDeCarregar(); versaoEstado++;
}
juce::AudioProcessorEditor* Base::createEditor() { return new Janela(*this); }

}  // namespace comum
