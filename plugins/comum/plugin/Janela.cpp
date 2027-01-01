#include "Janela.h"

#include <cmath>
#include <optional>

#include "BinaryData.h"

using Web = juce::WebBrowserComponent;

namespace comum {

static std::optional<Web::Resource> recurso(const juce::String& caminho) {
  const auto nome = caminho == "/" ? juce::String("index.html") : caminho.fromFirstOccurrenceOf("/", false, false);
  for (int i = 0; i < Painel::namedResourceListSize; i++) {
    if (nome != Painel::originalFilenames[i]) continue;
    int tam = 0; const char* d = Painel::getNamedResource(Painel::namedResourceList[i], tam);
    const auto* b = reinterpret_cast<const std::byte*>(d);
    const auto ext = nome.fromLastOccurrenceOf(".", false, false);
    return Web::Resource{std::vector<std::byte>(b, b + tam), ext == "html" ? "text/html" : ext == "js" ? "text/javascript" : ext == "css" ? "text/css" : "font/woff2"};
  }
  return std::nullopt;
}

Web::Options Janela::opcoes(Janela& e) {
  return Web::Options{}
#if JUCE_WINDOWS
    .withBackend(Web::Options::Backend::webview2)
#endif
    .withWinWebView2Options(Web::Options::WinWebView2{}
      .withUserDataFolder(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(juce::String(e.proc.ficha.etiqueta) + "WebView"))
      .withBackgroundColour(juce::Colour(0xff171a1d)))
    .withKeepPageLoadedWhenBrowserIsHidden()
    .withNativeIntegrationEnabled()
    .withEventListener("painel", [&e](juce::var m) { e.recebe(m); })
    .withResourceProvider([](const juce::String& c) { return recurso(c); });
}

Janela::Janela(Base& p) : AudioProcessorEditor(p), proc(p) {
  for (auto& d : proc.ficha.defs) nomes.add(d.id);
  enviados.assign((size_t) nomes.size(), 0.0f);
  const auto o = opcoes(*this);
  if (Web::areOptionsSupported(o)) { web = std::make_unique<Web>(o); addAndMakeVisible(*web); }
  const int l = proc.larguraJanela;                        // lido antes: os limites abaixo já chamam resized()
  setResizable(true, true);
  getConstrainer()->setFixedAspectRatio((double) proc.ficha.largura / proc.ficha.altura);
  setResizeLimits(proc.larguraMin(), alturaPara(proc.larguraMin()), proc.larguraMax(), alturaPara(proc.larguraMax()));
  setSize(l, alturaPara(l));
  if (web) web->goToURL(Web::getResourceProviderRoot());
  startTimerHz(30);
}
Janela::~Janela() { stopTimer(); fimDosGestos(); proc.janelaFechou(); }
void Janela::resized() { proc.larguraJanela = getWidth(); if (web) web->setBounds(getLocalBounds()); }
void Janela::paint(juce::Graphics& g) {
  g.fillAll(juce::Colour(0xff171a1d));
  if (!web) {
    g.setColour(juce::Colours::white); g.setFont(18.0f);
    g.drawFittedText(juce::String::fromUTF8("O painel precisa do Microsoft Edge WebView2 Runtime. Instale-o pelo site da Microsoft e abra esta janela de novo. O som funciona sem ele."), getLocalBounds().reduced(40), juce::Justification::centred, 4);
  }
}

void Janela::manda(juce::DynamicObject* o) { const juce::var v(o); if (web) web->emitEventIfBrowserIsVisible("plugin", v); }

void Janela::fimDosGestos() { for (auto* p : gestos) p->endChangeGesture(); gestos.clear(); }

void Janela::recebe(const juce::var& m) {
  const auto t = m.getProperty("t", {}).toString(); const auto d = m.getProperty("d", {});
  const auto num = [&m](const char* k) { return (float) (double) m.getProperty(k, 0.0); };
  if (t == "p") {
    const auto k = m.getProperty("k", {}).toString(); const float v = num("v");
    if (const int i = nomes.indexOf(k); i >= 0) {
      auto* p = proc.apvts.getParameter(k); enviados[(size_t) i] = v;
      if (gestos.insert(p).second) p->beginChangeGesture();
      p->setValueNotifyingHost(p->convertTo0to1(v));
    }
    else proc.mensagem(m);
  }
  else if (t == "fim") fimDosGestos();
  else if (t == "on") proc.envia({Base::on, num("n"), m.hasProperty("v") ? juce::jlimit(1, 127, (int) num("v")) : 100});
  else if (t == "off") proc.envia({Base::off, num("n")});
  else if (t == "panico") proc.envia({Base::panico, 0});
  else if (t == "estado") proc.guardaEstado(d.toString());
  else if (t == "memorias") proc.guardaMemorias(d.toString());
  else if (t == "pronto") { pronta = true; mandaTudo(); }
  else if (t == "salvaArquivo") {
    arquivo = std::make_unique<juce::FileChooser>(juce::String::fromUTF8("Salvar memórias"), juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(m.getProperty("nome", {}).toString()), "*.json");
    arquivo->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [texto = d.toString()](const juce::FileChooser& c) {
      if (const auto f = c.getResult(); f != juce::File()) f.replaceWithText(texto); });
  }
  else if (t == "abreArquivo") {
    arquivo = std::make_unique<juce::FileChooser>(juce::String::fromUTF8("Abrir memórias"), juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.json");
    arquivo->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) {
      const auto f = c.getResult(); if (!f.existsAsFile()) return;
      auto* o = new juce::DynamicObject(); o->setProperty("t", "arquivo"); o->setProperty("d", f.getSize() < 8000000 ? f.loadFileAsString() : juce::String()); manda(o); });
  }
  else if (t == "abreAudio") {
    juce::AudioFormatManager formatos; formatos.registerBasicFormats();
    arquivo = std::make_unique<juce::FileChooser>(juce::String::fromUTF8("Abrir áudio"), juce::File::getSpecialLocation(juce::File::userMusicDirectory), formatos.getWildcardForAllFormats());
    arquivo->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) {
      const auto f = c.getResult(); if (f.existsAsFile()) mandaAudio(f); });
  }
  else proc.mensagem(m);
}

// Em mono, float32 em base64. Só os primeiros 12 s viajam; a página usa `total` para avisar que não cabe tudo.
void Janela::mandaAudio(const juce::File& f) {
  juce::AudioFormatManager formatos; formatos.registerBasicFormats();
  auto* o = new juce::DynamicObject(); o->setProperty("t", "audio"); o->setProperty("nome", f.getFileName());
  if (const std::unique_ptr<juce::AudioFormatReader> r(formatos.createReaderFor(f)); r && r->sampleRate > 0 && r->numChannels > 0) {
    const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) (12 * r->sampleRate)), canais = (int) juce::jmin(2u, r->numChannels);
    juce::AudioBuffer<float> b(canais, juce::jmax(1, n)); b.clear(); r->read(&b, 0, n, 0, true, true);
    if (canais == 2) { b.addFrom(0, 0, b, 1, 0, n); b.applyGain(0, 0, n, 0.5f); }
    o->setProperty("fs", r->sampleRate); o->setProperty("total", (double) r->lengthInSamples); o->setProperty("d", juce::Base64::toBase64(b.getReadPointer(0), (size_t) n * sizeof(float)));
  }
  manda(o);
}

void Janela::mandaTudo() {
  auto* ps = new juce::DynamicObject();
  for (int i = 0; i < nomes.size(); i++) { const float v = proc.valor(i); enviados[(size_t) i] = v; ps->setProperty(nomes[i], v); }
  auto* o = new juce::DynamicObject();
  o->setProperty("t", "carrega"); o->setProperty("p", juce::var(ps)); o->setProperty("estado", proc.estado()); o->setProperty("memorias", proc.memorias());
  versao = proc.versaoEstado; acesas = {}; luzes = -1; manda(o);
}

void Janela::timerCallback() {
  if (!pronta) return;
  if (versao != proc.versaoEstado) { mandaTudo(); return; }
  auto* ps = new juce::DynamicObject(); const juce::var guarda(ps); bool mudou = false;
  for (int i = 0; i < nomes.size(); i++) {
    const float v = proc.valor(i); const auto& d = proc.ficha.defs[(size_t) i];
    if (std::abs(v - enviados[(size_t) i]) > (d.tipo == Tipo::livre ? 1e-5f * (d.max - d.min) : 1e-3f)) { enviados[(size_t) i] = v; ps->setProperty(nomes[i], v); mudou = true; }
  }
  if (mudou) { auto* o = new juce::DynamicObject(); o->setProperty("t", "params"); o->setProperty("p", guarda); manda(o); }

  auto* o = new juce::DynamicObject(); const juce::var tique(o); o->setProperty("t", "tique"); bool algo = false;
  if (const int x = proc.luzes; x != luzes) { luzes = x; o->setProperty("luzes", x); algo = true; }
  juce::Array<juce::var> liga, desliga;
  for (int b = 0; b < 2; b++) {
    const juce::uint64 agora = proc.soando[(size_t) b], dif = agora ^ acesas[(size_t) b]; acesas[(size_t) b] = agora;
    if (dif) for (int j = 0; j < 64; j++) if (dif >> j & 1) (agora >> j & 1 ? liga : desliga).add(b * 64 + j);
  }
  if (!liga.isEmpty()) { o->setProperty("liga", liga); algo = true; }
  if (!desliga.isEmpty()) { o->setProperty("desliga", desliga); algo = true; }
  if (proc.noTique(*o)) algo = true;
  if (algo && web) web->emitEventIfBrowserIsVisible("plugin", tique);
}

}  // namespace comum
