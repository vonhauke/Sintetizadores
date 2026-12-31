#include "Editor.h"

#include <cmath>
#include <optional>

#include "BinaryData.h"

using Web = juce::WebBrowserComponent;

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

Web::Options Editor::opcoes(Editor& e) {
  return Web::Options{}
#if JUCE_WINDOWS
    .withBackend(Web::Options::Backend::webview2)
#endif
    .withWinWebView2Options(Web::Options::WinWebView2{}
      .withUserDataFolder(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Monza106WebView"))
      .withBackgroundColour(juce::Colour(0xff171a1d)))
    .withKeepPageLoadedWhenBrowserIsHidden()
    .withNativeIntegrationEnabled()
    .withEventListener("painel", [&e](juce::var m) { e.recebe(m); })
    .withResourceProvider([](const juce::String& c) { return recurso(c); });
}

Editor::Editor(Processador& p) : AudioProcessorEditor(p), proc(p), nomes(Processador::ids()) {
  nomes.add("transpose"); enviados.assign((size_t) nomes.size(), 0.0f);
  const auto o = opcoes(*this);
  if (Web::areOptionsSupported(o)) { web = std::make_unique<Web>(o); addAndMakeVisible(*web); }
  const int l = proc.larguraJanela;                        // lido antes: os limites abaixo já chamam resized()
  setResizable(true, true);
  getConstrainer()->setFixedAspectRatio((double) LARGURA / ALTURA);
  setResizeLimits(660, 660 * ALTURA / LARGURA, 1980, 1980 * ALTURA / LARGURA);
  setSize(l, juce::roundToInt(l * (double) ALTURA / LARGURA));
  if (web) web->goToURL(Web::getResourceProviderRoot());
  startTimerHz(30);
}
Editor::~Editor() { stopTimer(); fimDosGestos(); }
void Editor::resized() { proc.larguraJanela = getWidth(); if (web) web->setBounds(getLocalBounds()); }
void Editor::paint(juce::Graphics& g) {
  g.fillAll(juce::Colour(0xff171a1d));
  if (!web) {
    g.setColour(juce::Colours::white); g.setFont(18.0f);
    g.drawFittedText(juce::String::fromUTF8("O painel precisa do Microsoft Edge WebView2 Runtime. Instale-o pelo site da Microsoft e abra esta janela de novo. O som funciona sem ele."), getLocalBounds().reduced(40), juce::Justification::centred, 4);
  }
}

void Editor::manda(juce::DynamicObject* o) { const juce::var v(o); if (web) web->emitEventIfBrowserIsVisible("plugin", v); }

void Editor::fimDosGestos() { for (auto* p : gestos) p->endChangeGesture(); gestos.clear(); }

void Editor::recebe(const juce::var& m) {
  const auto t = m.getProperty("t", {}).toString(); const auto d = m.getProperty("d", {});
  const auto num = [&m](const char* k) { return (float) (double) m.getProperty(k, 0.0); };
  using E = Processador::Evento;
  if (t == "p") {
    const auto k = m.getProperty("k", {}).toString(); const float v = num("v");
    if (k == "bend") proc.envia({E::bend, juce::jlimit(-1.0f, 1.0f, v)});
    else if (k == "lfoTrig") proc.envia({E::trig, juce::jlimit(0.0f, 1.0f, v)});
    else if (const int i = nomes.indexOf(k); i >= 0) {
      auto* p = proc.apvts.getParameter(k); enviados[(size_t) i] = v;
      if (gestos.insert(p).second) p->beginChangeGesture();
      p->setValueNotifyingHost(p->convertTo0to1(v));
    }
  }
  else if (t == "fim") fimDosGestos();
  else if (t == "on") proc.envia({E::on, num("n")});
  else if (t == "off") proc.envia({E::off, num("n")});
  else if (t == "panico") proc.envia({E::panico, 0});
  else if (t == "estado") proc.guardaEstado(d.toString());
  else if (t == "memorias") proc.guardaMemorias(d.toString());
  else if (t == "pronto") { pronta = true; mandaTudo(); }
  else if (t == "salvaArquivo") {
    arquivo = std::make_unique<juce::FileChooser>(juce::String::fromUTF8("Salvar as 128 memórias"), juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(m.getProperty("nome", {}).toString()), "*.json");
    arquivo->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [texto = d.toString()](const juce::FileChooser& c) {
      if (const auto f = c.getResult(); f != juce::File()) f.replaceWithText(texto); });
  }
  else if (t == "abreArquivo") {
    arquivo = std::make_unique<juce::FileChooser>(juce::String::fromUTF8("Abrir memórias"), juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.json");
    arquivo->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) {
      const auto f = c.getResult(); if (!f.existsAsFile()) return;
      auto* o = new juce::DynamicObject(); o->setProperty("t", "arquivo"); o->setProperty("d", f.getSize() < 1000000 ? f.loadFileAsString() : juce::String()); manda(o); });
  }
}

void Editor::mandaTudo() {
  auto* ps = new juce::DynamicObject();
  for (int i = 0; i < nomes.size(); i++) { const float v = proc.apvts.getRawParameterValue(nomes[i])->load(); enviados[(size_t) i] = v; ps->setProperty(nomes[i], v); }
  auto* o = new juce::DynamicObject();
  o->setProperty("t", "carrega"); o->setProperty("p", juce::var(ps)); o->setProperty("estado", proc.estado()); o->setProperty("memorias", proc.memorias());
  versao = proc.versaoEstado; passo = -2; bpm = -1; acesas = {}; manda(o);
}

void Editor::timerCallback() {
  if (!pronta) return;
  if (versao != proc.versaoEstado) { mandaTudo(); return; }
  auto* ps = new juce::DynamicObject(); const juce::var guarda(ps); bool mudou = false;
  for (int i = 0; i < nomes.size(); i++) {
    const float v = proc.apvts.getRawParameterValue(nomes[i])->load();
    if (std::abs(v - enviados[(size_t) i]) > 1e-3f) { enviados[(size_t) i] = v; ps->setProperty(nomes[i], v); mudou = true; }
  }
  if (mudou) { auto* o = new juce::DynamicObject(); o->setProperty("t", "params"); o->setProperty("p", guarda); manda(o); }

  auto* o = new juce::DynamicObject(); const juce::var tique(o); o->setProperty("t", "tique"); bool algo = false;
  if (const int x = proc.passoAtual; x != passo) { passo = x; o->setProperty("passo", x); algo = true; }
  if (const float b = proc.bpmHost; std::abs(b - bpm) > 0.005f) { bpm = b; o->setProperty("bpm", b); algo = true; }
  juce::Array<juce::var> liga, desliga;
  for (int b = 0; b < 2; b++) {
    const juce::uint64 agora = proc.soando[(size_t) b], dif = agora ^ acesas[(size_t) b]; acesas[(size_t) b] = agora;
    if (dif) for (int j = 0; j < 64; j++) if (dif >> j & 1) (agora >> j & 1 ? liga : desliga).add(b * 64 + j);
  }
  if (!liga.isEmpty()) { o->setProperty("liga", liga); algo = true; }
  if (!desliga.isEmpty()) { o->setProperty("desliga", desliga); algo = true; }
  if (algo && web) web->emitEventIfBrowserIsVisible("plugin", tique);
}
