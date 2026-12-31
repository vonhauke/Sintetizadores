# Plugins VST3

Versões VST3 dos sintetizadores deste repositório. O som é refeito em C++ e conferido contra o motor da página; o painel é o da própria página.

| Plugin | Origem | Estado |
|---|---|---|
| Monza 106 | `106-original/` | piloto, à espera do teste no Ableton Live |

## Instalar no Mac (Apple Silicon)

1. No GitHub, abra **Actions → plugins**, entre na execução mais recente e baixe `monza-sintetizadores-macos-arm64`. É preciso estar conectado ao GitHub.
2. Abra os arquivos zip em Downloads até aparecer `Monza 106.vst3`. Deixe esse arquivo direto na pasta Downloads.
3. Feche o Live e rode no Terminal:

   ```
   sudo rm -rf "/Library/Audio/Plug-Ins/VST3/Monza 106.vst3"
   sudo cp -R ~/Downloads/"Monza 106.vst3" /Library/Audio/Plug-Ins/VST3/
   sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/Monza 106.vst3"
   sudo codesign --force --deep -s - "/Library/Audio/Plug-Ins/VST3/Monza 106.vst3"
   ```

   O plugin não tem assinatura da Apple. Sem as duas últimas linhas o macOS o bloqueia.
4. Abra o Live. O plugin aparece em **Plug-Ins → VST3 → Monza**. Se não aparecer, use **Settings → Plug-Ins → Rescan**.

## Instalar no Windows

Baixe `monza-sintetizadores-windows`, descompacte e copie a pasta `Monza 106.vst3` para `C:\Program Files\Common Files\VST3`. O painel usa o Microsoft Edge WebView2, que já vem no Windows 11 e na maioria dos Windows 10.

## O que muda em relação à página

- Todos os controles do painel são automatizáveis, e o Live salva tudo no projeto: controles, as 128 memórias, a sequência e o tamanho da janela.
- O sequenciador segue o andamento e a posição do Live. Com o Live parado, o Play toca sozinho. Um projeto salvo com o Play ligado só começa quando o Live toca.
- O teclado do computador não toca notas, para não disputar com os atalhos do Live.
- KEY TRANSPOSE vale só para o teclado da tela.
- O pânico corta a nota. Na página, com o VCA em ENV, ela continua soando.

## Teste no Live: Monza 106

Trilha MIDI nova, só com o plugin. Clique em **Zerar** duas vezes antes de cada item.

1. **Afinação.** Deixe estes valores e o resto como o Zerar deixou: RANGE 8', só a onda dente de serra ligada, SUB 0, NOISE 0, DCO LFO 0, HPF 1, VCF FREQ 127, VCF RES 0, VCF ENV 0, VCF LFO 0, VCA em GATE, VCA LEVEL 64, CHORUS OFF, VOLUME 8. Ponha o Tuner do Live depois do plugin e toque A3 no Live (nota MIDI 69). Espere A3, 440 Hz, com desvio de poucos cents.
2. **Timbre.** Compare as memórias A11 (Brass) e A15 (Moving Strings) com a página, com as mesmas notas.
3. **Automação.** Grave o movimento de VCF FREQ e toque de volta. O slider do painel deve se mover sozinho.
4. **Projeto.** Mude um slider, grave numa memória (WRITE), altere um passo da sequência, salve, feche e abra o Live. Tudo deve voltar.
5. **Sequenciador.** Ligue o Play do painel e dê Play no Live com o metrônomo. Os passos devem cair no tempo, também em loop e ao mudar o andamento.
6. **Janela.** Redimensione pelo canto, feche e reabra. Depois de clicar no painel, veja se a barra de espaço ainda dá Play no Live.
7. **Várias instâncias.** Abra quatro e olhe o medidor de CPU.

O item 6 é o de maior risco, porque o painel é uma página web dentro do Live.

## Compilar

C++17, CMake, Node e JUCE 8.0.4 (baixado sozinho). Os comandos exatos estão em `.github/workflows/plugins.yml`. No Linux: `cmake -S plugins -B b && cmake --build b && ctest --test-dir b`. A conversa entre painel e plugin é conferida com `node plugins/106/testes/painel.cjs b/106/painel` (precisa do Playwright).

Licença: AGPLv3 (`LICENSE`), exigida pelo uso gratuito do JUCE.
