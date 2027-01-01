# Plugins VST3

Versões VST3 dos sintetizadores deste repositório. O som é refeito em C++ e conferido contra o motor da página; o painel é o da própria página.

| Plugin | Origem | Estado |
|---|---|---|
| Monza 106 | `106-original/` | abre no Live (Mac); falta o roteiro de teste abaixo |
| Monza 20 | `ms20/` | testado e aprovado no Live (Mac) |
| Monza 2600 | `arp2600/` | pronto; falta testar no Live |
| Monza CZ | `cz101/` | pronto; falta testar no Live |
| Monza 8 | `jupiter8/` | pronto; falta testar no Live |
| Monza 7 | `dx7/` | pronto; falta testar no Live |

## Instalar no Mac (Apple Silicon)

1. No GitHub, abra **Actions → plugins**, entre na execução mais recente e baixe `monza-sintetizadores-macos-arm64`. É preciso estar conectado ao GitHub.
2. Abra os arquivos zip em Downloads até aparecerem os arquivos `.vst3`.
3. Feche o Live. No Finder, aperte **Cmd+Shift+G**, cole `/Library/Audio/Plug-Ins/VST3` e arraste para lá os plugins, escolhendo **Substituir** se já existirem.
4. Rode no Terminal, uma linha de cada vez:

   ```
   for p in "106" "20" "2600" "CZ" "8" "7"; do sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/Monza $p.vst3"; done
   for p in "106" "20" "2600" "CZ" "8" "7"; do sudo codesign --force --deep -s - "/Library/Audio/Plug-Ins/VST3/Monza $p.vst3"; done
   ```

   Os plugins não têm assinatura da Apple. Sem essas linhas o macOS os bloqueia, a cada versão baixada.
5. Abra o Live. Os plugins aparecem em **Plug-Ins → VST3 → Monza**. Se não aparecerem, em **Settings → Plug-Ins** segure **Option** e clique em **Rescan**: sem Option, o Live não tenta de novo um plugin que já falhou.

## Instalar no Windows

Baixe `monza-sintetizadores-windows`, descompacte e copie as pastas `.vst3` para `C:\Program Files\Common Files\VST3`. O painel usa o Microsoft Edge WebView2, que já vem no Windows 11 e na maioria dos Windows 10.

## O que muda em relação à página

- Todos os controles do painel são automatizáveis, e o Live salva tudo no projeto: controles, memórias, cabos e o tamanho da janela.
- Não há sequenciador, por decisão do usuário: no Live as notas vêm dos clipes. O mesmo vale para os próximos sintetizadores; as baterias têm sequenciador, preso ao Play e ao andamento do Live.
- O teclado do computador não toca notas, para não disputar com os atalhos do Live.
- Monza 106: KEY TRANSPOSE vale só para o teclado da tela.
- Monza 106: o pânico corta a nota. Na página, com o VCA em ENV, ela continua soando.
- Monza 20: o processador de sinal externo só recebe sinais do próprio painel de cabos, como na página. O pitch bend move a roda, que só age com cabo no jack RODA.
- Monza CZ: o canal MIDI e o program change da tela MIDI são só visuais. O segundo timbre do TONE MIX fica no projeto, mas não é automatizável.
- Monza 8: o arpejador fica, porque é do aparelho. Em EXT ele segue o Play e o andamento do Live, um passo por semicolcheia. Trocar o ASSIGN MODE com notas presas as solta, e soltar o HOLD tira do arpejador as teclas que não estão apertadas.
- Monza 7: o Hold do painel e o pedal de sustain (CC 64) se somam. Trocar POLY/MONO corta as notas presas. MIDI CHANNEL é só visual, e o program change não troca de voz. No COMPARE, o Live vê os controles da voz guardada enquanto ela toca.

## Teste no Live: Monza 106

Trilha MIDI nova, só com o plugin. Clique em **Zerar** duas vezes antes de cada item.

1. **Afinação.** Deixe estes valores e o resto como o Zerar deixou: RANGE 8', só a onda dente de serra ligada, SUB 0, NOISE 0, DCO LFO 0, HPF 1, VCF FREQ 127, VCF RES 0, VCF ENV 0, VCF LFO 0, VCA em GATE, VCA LEVEL 64, CHORUS OFF, VOLUME 8. Ponha o Tuner do Live depois do plugin e toque A3 no Live (nota MIDI 69). Espere A3, 440 Hz, com desvio de poucos cents.
2. **Timbre.** Compare as memórias A11 (Brass) e A15 (Moving Strings) com a página, com as mesmas notas.
3. **Automação.** Grave o movimento de VCF FREQ e toque de volta. O slider do painel deve se mover sozinho.
4. **Projeto.** Mude um slider, grave numa memória (WRITE), salve, feche e abra o Live. Tudo deve voltar.
5. **Janela.** Redimensione pelo canto, feche e reabra. Depois de clicar no painel, veja se a barra de espaço ainda dá Play no Live.
6. **Várias instâncias.** Abra quatro e olhe o medidor de CPU.

O item 5 é o de maior risco, porque o painel é uma página web dentro do Live.

## Teste no Live: Monza 20

Trilha MIDI nova, só com o plugin. Clique em **Zerar** duas vezes antes de cada item.

1. **Afinação.** Ponha VCO 2 LEVEL 0, PEAK do passa-baixas 0, CUTOFF do passa-baixas 10, EG2/EXT do passa-baixas 0 e SUSTAIN LEVEL 10; o resto fica como o Zerar deixou. Com o Tuner do Live depois do plugin, toque a nota MIDI 57 (A2 no Live). Espere A2, 220 Hz.
2. **Filtro.** Com o painel inicial, segure uma nota grave e suba PEAK e CUTOFF do passa-baixas. Compare com a página.
3. **Cabos.** Ligue OUT do SAMPLE HOLD em TOTAL, WHITE em IN do SAMPLE HOLD e o segundo OUT do MODULATION GENERATOR em CLOCK. Ponha MG/T.EXT do passa-baixas em 5. O brilho deve saltar ao acaso, no ritmo de FREQUENCY.
4. **Projeto.** Salve com os cabos ligados, feche e abra o Live. Cabos e controles devem voltar.
5. **Automação.** Grave o movimento do CUTOFF do passa-baixas e toque de volta. O knob deve girar sozinho.

## Como acrescentar um plugin

Cada pasta traz `motor/`, `plugin/Processador.*`, `testes/` e `gera-painel.mjs`. O resto está em `comum/`: `monza.cmake` (build), `plugin/Base.*` (parâmetros, projeto, MIDI), `plugin/Janela.*`, `Teclas.h` (Hold), `painel.mjs` e `ponte.js`.

## Compilar

C++17, CMake, Node e JUCE 8.0.4 (baixado sozinho). Os comandos exatos estão em `.github/workflows/plugins.yml`. No Linux: `cmake -S plugins -B b && cmake --build b && ctest --test-dir b`. A conversa entre painel e plugin é conferida com `node plugins/<pasta>/testes/painel.cjs b/<pasta>/painel`, para cada plugin (precisa do Playwright).

Licença: AGPLv3 (`LICENSE`), exigida pelo uso gratuito do JUCE.
