// Gera a página do plugin a partir de arp2600/index.html, sem alterar a original.
// Uso: node gera-painel.mjs <pasta de saída>
import { abre, escreve } from '../comum/painel.mjs';
const LARGURA = 2024, ALTURA = 1298;                       // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha } = abre('arp2600/index.html');
moldura('Clone do ARP 2600', 'Monza 2600', LARGURA, ALTURA, `.tecl-nav{display:none}
.acessorios .barra{margin:0!important}
.estado{flex:1}
.tecl{margin:0 auto}
`);
bloco('  <footer>', '</div>\n\n<!-- Motor de som', '');
// armazenamento e áudio passam para o plugin; a página só guarda os cabos
troca('const $ = id => document.getElementById(id);', 'const $ = id => document.getElementById(id);\nconst localStorage = PONTE.armazem;');
bloco('  tSalva = setTimeout(() => { try {', '}\nconst diz', "  tSalva = setTimeout(() => localStorage.setItem(CHAVE + ':estado', JSON.stringify({ cabos: st.cabos })), 0);\n");
bloco('let ctx = null, no = null', "const barra = $('audio-bar');", "const manda = m => { if (m.t !== 'cabos') PONTE.manda(m); };\n");   // os cabos vão com o estado do projeto
bloco('function pintaBarra() {', '/* ---------- controles ---------- */', 'function ligaAudio() {}\n\n');
// controles viram parâmetros; as chaves do teclado também
bloco('/* valor que o motor recebe: nos três controles', 'function setP(k, v) {', '');
troca("st.p[k] = v; manda({ t: 'p', k, v: efetivo(k) });", 'st.p[k] = v; PONTE.param(k, v);');
troca("st.sw[k] = v; manda({ t: 'p', k, v: efetivo(k) });", "st.sw[k] = v; PONTE.param(k + 'On', v);");
troca("ligado = v; if (saida && ctx) saida.gain.setTargetAtTime(v ? 1 : 0, ctx.currentTime, 0.015); pintaPower();", "ligado = v; PONTE.param('power', +v); pintaPower();");
// o Hold vive no plugin
bloco("$('hold').addEventListener('click', () => {", "const TECL = $('tecl')", "const poeHold = v => { st.hold = !!v; $('hold').setAttribute('aria-pressed', st.hold); PONTE.param('hold', +st.hold); };\n$('hold').addEventListener('click', () => poeHold(!st.hold));\n\n");
troca('  if (st.hold) { if (presasHold.has(nota)) return; presasHold.add(nota); }\n', '');
troca('  if (st.hold) return;\n', '');
// sem sequenciador: no Live as notas vêm dos clipes
bloco('      <button type="button" class="bp" id="seq-play"', '      <button type="button" class="bp" id="hold"', '');
bloco('    </div>\n    <div class="passos-rol">', '      <button type="button" class="bp" id="midi">', '');
bloco('/* ---------- acessórios: sequenciador de 16 passos', '/* botão com confirmação em dois toques', '');
troca("  if (!midi && selPasso >= 0) { st.seq.passos[selPasso] = { n: nota, m: 'n' }; selPasso = (selPasso + 1) % 16; pintaSeq(); salva(); }\n", '');
troca(' if (seqTocando) seqPara();', '');
troca(' selPasso = -1;', '');
troca(" seq: { bpm: 110, tonica: 0, escala: 'menor', passos: SEQ0() },", '');
bloco('  if (s.seq && Array.isArray(s.seq.passos)', '  st.oitava', '');
troca('Confirmar: zerar painel, cabos e sequência', 'Confirmar: zerar painel e cabos');
troca('Painel, cabos e sequência voltaram ao padrão.', 'Painel e cabos voltaram ao padrão.');
troca("$('hold').setAttribute('aria-pressed', 'false'); manda({ t: 'ps', p: pEfetivo() }); manda({ t: 'cabos', c: st.cabos }); pinta(); pintaCabos(); pintaSeq(); salva();",
  'poeHold(0); { const { deriva, ...q } = st.p; PONTE.params(q); for (const k in st.sw) PONTE.param(k + \'On\', st.sw[k]); } pinta(); pintaCabos(); salva();');
// teclado do computador: desligado, para não disputar com os atalhos do Live
bloco("document.addEventListener('keydown', e => {\n  if (digitando(e)", '/* Web MIDI', '');
troca('const fisicasPc = new Map();\n', '');
troca('(só desenho; o som já sai pelo dispositivo de áudio)', '(só desenho)');
// tamanho fixo: quem encolhe é a janela
bloco('function ajusta() {', 'carrega(guardado);', '');
// o que o plugin manda para a página
troca('pinta(); pintaCabos(); pintaSeq(); ajusta();\nrequestAnimationFrame(() => rola(0));\n', `pinta(); pintaCabos();
PONTE.escala(${LARGURA}, ${ALTURA});
function recebeParams(o) {
  for (const k in o) {
    const v = o[k], s = k.replace(/On$/, '');
    if (k in st.p) st.p[k] = Math.round(v * 1e5) / 1e5;
    else if (s !== k && s in st.sw) st.sw[s] = v ? 1 : 0;
    else if (k === 'hold') poeHold(v);
    else if (k === 'power') ligado = !!v;
  }
}
PONTE.liga(m => {
  if (m.t === 'params') { recebeParams(m.p); pinta(); }
  else if (m.t === 'carrega') {           // janela aberta ou projeto carregado
    recebeParams(m.p); pend = null; st.cabos = [];
    try { st.cabos = cabosOk((JSON.parse(m.estado || 'null') || {}).cabos); } catch (e) {}
    pinta(); pintaCabos();
  }
  else if (m.t === 'tique') {             // ~30 vezes por segundo, só o que mudou
    for (const n of m.liga || []) if (teclas[n]) teclas[n].classList.add('on');
    for (const n of m.desliga || []) if (teclas[n]) teclas[n].classList.remove('on');
  }
});
`);
escreve(fecha(), process.argv[2]);
