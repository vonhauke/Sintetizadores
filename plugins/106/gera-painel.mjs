// Gera a página do plugin a partir de 106-original/index.html, sem alterar a original.
// Cada troca precisa achar o trecho exatamente uma vez; se a página mudar, o build para aqui.
// Uso: node gera-painel.mjs <pasta de saída>
import { readFileSync, writeFileSync, mkdirSync, copyFileSync, readdirSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
export const LARGURA = 1650, ALTURA = 1006;
const aqui = dirname(fileURLToPath(import.meta.url)), raiz = join(aqui, '..', '..');

export function gera() {
  let h = readFileSync(join(raiz, '106-original/index.html'), 'utf8').replace(/\r\n/g, '\n');
  const troca = (de, para) => { const n = h.split(de).length - 1; if (n !== 1) throw new Error(`gera-painel: esperava 1 ocorrência, achei ${n}: ${de.slice(0, 90)}`); h = h.replace(de, () => para); };
  const bloco = (ini, fim, para) => { const a = h.indexOf(ini), b = h.indexOf(fim, a); if (a < 0 || b < 0 || h.indexOf(ini, a + 1) >= 0) throw new Error('gera-painel: bloco não encontrado: ' + ini.slice(0, 90)); h = h.slice(0, a) + para + h.slice(b); };

  troca('<title>Clone do Juno-106</title>', '<title>Monza 106</title>');
  troca('../fonts/fonts.css', 'fonts.css');
  troca('<script src="../voltar.js"></script>', '');
  troca('</head>', `<style>
html,body{overflow:hidden;height:100%}
body{width:${LARGURA}px;height:${ALTURA}px;transform-origin:0 0;user-select:none;-webkit-user-select:none}
.wrap{max-width:none;padding:10px}
.audio-bar,#midi,footer,.acessorios>p{display:none!important}
.acessorios{margin-top:12px;padding:10px 14px}
</style>
<script src="ponte.js"></script>
</head>`);
  // armazenamento e áudio passam para o plugin
  troca("const $ = id => document.getElementById(id);", "const $ = id => document.getElementById(id);\nconst localStorage = PONTE.armazem;");
  troca('canal: st.canal })); } catch (e) {} }, 300);', 'canal: st.canal })); } catch (e) {} }, 0);');
  bloco('function manda(m) {', "const barra = $('audio-bar');", 'const manda = m => PONTE.manda(m);\n');
  bloco('function pintaBarra() {', '/* ---------- controles ---------- */', 'function ligaAudio() {}\n\n');
  // controles viram parâmetros, com o valor que aparece na tela
  troca("st.p[k] = v; manda({ t: 'p', k, v });", 'st.p[k] = v; PONTE.param(k, v);');
  troca("st.perf[k] = v; if (PERF_MOTOR[k]) manda({ t: 'p', k, v: PERF_MOTOR[k](v) });", 'st.perf[k] = v; PONTE.param(k, v);');
  troca("manda({ t: 'ps', p: paraMotor() }); pinta(); pintaSeq(); salva(); diz('Painel", "PONTE.params({ ...st.p, ...st.perf, hold: 0 }); pinta(); pintaSeq(); salva(); diz('Painel");
  // Hold e sequenciador vivem no plugin
  bloco("$('hold').addEventListener('click', () => {", "const TECL = $('tecl')", "const poeHold = v => { st.hold = !!v; $('hold').setAttribute('aria-pressed', st.hold); PONTE.param('hold', +st.hold); };\n$('hold').addEventListener('click', () => poeHold(!st.hold));\n\n");
  troca('  if (st.hold) { if (presasHold.has(n)) return; presasHold.add(n); }\n', '');
  troca('  if (st.hold) return;\n', '');
  bloco('/* Agendamento: um temporizador curto', "$('seq-play').addEventListener", `function poeSeq(v) { seqTocando = !!v; $('seq-play').setAttribute('aria-pressed', String(seqTocando)); $('seq-play').textContent = seqTocando ? 'Stop' : 'Play'; if (!v) marcaPasso(-1); PONTE.param('seq', +seqTocando); }
const marcaPasso = i => cel.forEach((x, j) => x.c.classList.toggle('agora', i === j));
const seqToca = () => poeSeq(1), seqPara = () => poeSeq(0);
`);
  // teclado do computador: desligado, para não disputar com os atalhos do Live
  bloco("document.addEventListener('keydown', e => {\n  if (digitando(e)", 'const fisicasPc', '');
  // arquivos pela janela do sistema
  bloco('function fitaAcao(r) {', "/* bloco à esquerda do teclado", `function fitaAcao(r) {
  if (r === 'SAVE') { PONTE.emite({ t: 'salvaArquivo', nome: 'monza-106-memorias.json', d: JSON.stringify({ formato: 'sint-106-patches', versao: 1, patches }, null, 1) }); return; }
  fitaModo = r; PONTE.emite({ t: 'abreArquivo' });
}
function leFita(txt) {
  try {
    const d = JSON.parse(txt);
    if (!d || d.formato !== 'sint-106-patches' || !Array.isArray(d.patches) || d.patches.length !== 128 || !d.patches.every(hexOk)) throw 0;
    if (fitaModo === 'VERIFY') { const ok = d.patches.every((x, i) => x === patches[i]); mostra(ok ? 'OK' : 'Er'); diz(ok ? 'O arquivo é igual às memórias.' : 'O arquivo é diferente das memórias.'); }
    else { patches = d.patches.slice(); salvaPatches(); if (!st.mem.manual) escolhe(st.mem.g, st.mem.b, st.mem.n); mostra('OK'); diz('Memórias carregadas do arquivo.'); }
  } catch (err) { mostra('Er'); diz('Não foi possível ler o arquivo (formato inesperado).'); }
}

`);
  // o que o plugin manda para a página
  troca("$('hold').setAttribute('aria-pressed', 'false');\npinta(); pintaSeq();\n", `$('hold').setAttribute('aria-pressed', 'false');
pinta(); pintaSeq();
PONTE.escala(${LARGURA}, ${ALTURA});
function recebeParams(o) {
  for (const k in o) {
    const v = o[k];
    if (k in st.p) { if (st.p[k] !== v) { st.p[k] = v; if (!st.mem.manual) st.mem.edit = true; } }
    else if (k in st.perf) st.perf[k] = Math.round(v * 10) / 10;
    else if (k === 'hold') poeHold(v); else if (k === 'seq') poeSeq(v);
  }
}
PONTE.liga(m => {
  if (m.t === 'params') { recebeParams(m.p); pinta(); }
  else if (m.t === 'carrega') {           // janela aberta ou projeto carregado
    try { const a = JSON.parse(m.memorias || 'null'); patches = Array.isArray(a) && a.length === 128 && a.every(hexOk) ? a : FAB.slice(); } catch (e) { patches = FAB.slice(); }
    recebeParams(m.p); st.mem = { g: 0, b: 0, n: 0, manual: false, edit: false };
    try {
      const s = JSON.parse(m.estado || 'null');
      if (s) {
        if (s.mem) st.mem = { g: s.mem.g & 1, b: s.mem.b & 7, n: s.mem.n & 7, manual: !!s.mem.manual, edit: !!s.mem.edit };
        if (s.seq && Array.isArray(s.seq.passos) && s.seq.passos.length === 16) st.seq = { bpm: limita(+s.seq.bpm || 120, 30, 300), tonica: limita(s.seq.tonica | 0, 0, 11), escala: ESCALAS[s.seq.escala] ? s.seq.escala : 'menor',
          passos: s.seq.passos.map(x => ({ n: limita(x.n | 0, 24, 108), m: 'npl'.includes(x.m) && x.m ? x.m : 'n' })) };
        st.oitava = limita((s.oitava | 0) || 48, 24, 84); st.canal = limita(s.canal | 0, 0, 16);
      }
    } catch (e) {}
    pinta(); pintaSeq();
  }
  else if (m.t === 'tique') {             // ~30 vezes por segundo, só o que mudou
    if ('passo' in m) marcaPasso(m.passo);
    if ('bpm' in m) { const c = $('seq-bpm'); c.disabled = m.bpm > 0; c.title = m.bpm > 0 ? 'Segue o andamento do Live' : ''; c.value = m.bpm > 0 ? Math.round(m.bpm * 100) / 100 : st.seq.bpm; }
    for (const n of m.liga || []) if (teclas[n]) teclas[n].classList.add('on');
    for (const n of m.desliga || []) if (teclas[n]) teclas[n].classList.remove('on');
  }
  else if (m.t === 'arquivo') setTimeout(() => leFita(m.d), 0);   // fora da recepção, porque muda os parâmetros
});
`);
  // só ASCII, para os acentos não dependerem da codificação que cada navegador embutido assume
  return h.split(/(<script[\s\S]*?<\/script>)/).map((x, i) => i % 2
    ? x.replace(/[^\x00-\x7f]/g, c => '\\u' + c.charCodeAt(0).toString(16).padStart(4, '0'))
    : x.replace(/[^\x00-\x7f]/gu, c => `&#${c.codePointAt(0)};`)).join('');
}

export function escreve(saida) {
  mkdirSync(saida, { recursive: true });
  writeFileSync(join(saida, 'index.html'), gera());
  copyFileSync(join(aqui, '..', 'comum', 'ponte.js'), join(saida, 'ponte.js'));
  for (const f of readdirSync(join(raiz, 'fonts'))) if (/\.(css|woff2)$/.test(f)) copyFileSync(join(raiz, 'fonts', f), join(saida, f));
}
if (process.argv[1] === fileURLToPath(import.meta.url)) escreve(process.argv[2]);
