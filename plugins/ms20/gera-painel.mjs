// Gera a página do plugin a partir de ms20/index.html, sem alterar a original.
// Uso: node gera-painel.mjs <pasta de saída>
import { abre, escreve } from '../comum/painel.mjs';
const LARGURA = 1530, ALTURA = 868;                        // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha } = abre('ms20/index.html');
moldura('Clone do Korg MS-20', 'Monza 20', LARGURA, ALTURA, `.tecl-nav{display:none}
.painel{justify-content:center}
.acessorios .barra{margin:0}
.estado{flex:1}
`);
bloco('  <footer>', '</div>\n\n<!-- Motor de som', '');
// armazenamento e áudio passam para o plugin; a página só guarda os cabos
troca('const $ = id => document.getElementById(id);', 'const $ = id => document.getElementById(id);\nconst localStorage = PONTE.armazem;');
bloco('  tSalva = setTimeout(() => { try { const p =', '}\nconst diz', "  tSalva = setTimeout(() => localStorage.setItem(CHAVE + ':estado', JSON.stringify({ cabos: st.cabos })), 0);\n");
bloco('function manda(m) {', "const barra = $('audio-bar');", 'const manda = m => PONTE.manda(m);\n');
bloco('function pintaBarra() {', '/* ---------- controles ---------- */', 'function ligaAudio() {}\n\n');
// controles viram parâmetros
troca("st.p[k] = v; manda({ t: 'p', k, v });", 'st.p[k] = v; PONTE.param(k, v);');
// o Hold vive no plugin
bloco("$('hold').addEventListener('click', () => {", "const TECL = $('tecl')", "const poeHold = v => { st.hold = !!v; $('hold').setAttribute('aria-pressed', st.hold); PONTE.param('hold', +st.hold); };\n$('hold').addEventListener('click', () => poeHold(!st.hold));\n\n");
troca('  if (st.hold) { if (presasHold.has(nota)) return; presasHold.add(nota); }\n', '');
troca('  if (st.hold) return;\n', '');
// sem sequenciador: no Live as notas vêm dos clipes
bloco('    <p>Sequenciador de 16 passos', '      <button type="button" class="bp" id="hold"', '    <div class="barra">\n');
bloco('    </div>\n    <div class="passos-rol">', '      <button type="button" class="bp" id="midi">', '');
bloco('/* ---------- acessórios: sequenciador de 16 passos', '/* botão com confirmação em dois toques', '');
troca("  if (!midi && selPasso >= 0) { st.seq.passos[selPasso] = { n: nota, m: 'n' }; selPasso = (selPasso + 1) % 16; pintaSeq(); salva(); }\n", '');
troca(' if (seqTocando) seqPara();', '');
troca(' selPasso = -1;', '');
troca(" seq: { bpm: 120, tonica: 0, escala: 'menor', passos: SEQ0() },", '');
bloco('    if (s.seq && Array.isArray(s.seq.passos)', '    st.oitava', '');
troca('Confirmar: zerar painel, cabos e sequência', 'Confirmar: zerar painel e cabos');
troca('Painel, cabos e sequência voltaram ao padrão.', 'Painel e cabos voltaram ao padrão.');
troca("$('hold').setAttribute('aria-pressed', 'false'); manda({ t: 'ps', p: st.p }); mandaCabos(); pinta(); pintaCabos(); pintaSeq(); salva();",
  'poeHold(0); PONTE.params(st.p); pinta(); pintaCabos(); salva();');
// teclado do computador: desligado, para não disputar com os atalhos do Live
bloco("document.addEventListener('keydown', e => {\n  if (digitando(e)", '/* Web MIDI', '');
troca('const fisicasPc = new Map();\n', '');
// os cabos vão com o estado do projeto
troca("function mandaCabos() { manda({ t: 'cabos', c: st.cabos }); }", 'function mandaCabos() {}');
troca('é a saída de som desta página', 'é a saída de som do plugin');
// o que o plugin manda para a página
troca("$('hold').setAttribute('aria-pressed', 'false');\npinta(); pintaCabos(); pintaSeq();\n", `$('hold').setAttribute('aria-pressed', 'false');
pinta(); pintaCabos();
PONTE.escala(${LARGURA}, ${ALTURA});
function recebeParams(o) {
  for (const k in o) {
    const v = o[k];
    if (k in st.p) st.p[k] = Math.round(v * 100) / 100;
    else if (k === 'hold') poeHold(v);
  }
}
PONTE.liga(m => {
  if (m.t === 'params') { recebeParams(m.p); pinta(); }
  else if (m.t === 'carrega') {           // janela aberta ou projeto carregado
    recebeParams(m.p); st.cabos = {}; jSel = null;
    try { const c = (JSON.parse(m.estado || 'null') || {}).cabos || {}; for (const d of DD.DESTINOS) if (DD.FONTES.includes(c[d])) st.cabos[d] = c[d]; } catch (e) {}
    pinta(); pintaCabos();
  }
  else if (m.t === 'tique') {             // ~30 vezes por segundo, só o que mudou
    if (m.luzes != null) pintaLeds({ mg: m.luzes & 1, pk: m.luzes & 2, et: m.luzes & 4 });
    for (const n of m.liga || []) if (teclas[n]) teclas[n].classList.add('on');
    for (const n of m.desliga || []) if (teclas[n]) teclas[n].classList.remove('on');
  }
});
`);
escreve(fecha(), process.argv[2]);
