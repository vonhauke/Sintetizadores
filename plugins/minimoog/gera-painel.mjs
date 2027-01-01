// Gera a página do plugin a partir de minimoog/index.html, sem alterar a original.
// Uso: node gera-painel.mjs <pasta de saída>
import { abre, escreve } from '../comum/painel.mjs';
const LARGURA = 1580, ALTURA = 1106;                        // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha } = abre('minimoog/index.html', { sequenciador: true });   // só restam os estilos dele, que o botão Zerar usa
moldura('Clone do Minimoog', 'Monza D', LARGURA, ALTURA, '.kb-nav{display:none!important}\n');
bloco('  <section class="accessory"', '\n</div>\n\n<script>', '');
troca('<div class="plate" aria-hidden="true"><b>minimoog</b><span>Model D</span></div>', '<div class="plate" aria-hidden="true"><b>monza</b><span>Model D</span></div>');
troca('  volume:.6, seqTempo:.4, seqGate:.6\n', '  volume:.6\n');
// estado, áudio e lógica de notas passam para o plugin
bloco('/* ---------- estado e persistência', '/* ---------- controles genéricos', `const st = {v:Object.assign({}, DEF), t:Object.assign({}, DEF_T), sw:Object.assign({}, DEF_SW)}, keyEls = {};
const save = () => {}, ensureAudio = () => {}, idx = id => Math.round(st.v[id] * (STEPS[id] - 1));
const applyV = id => PONTE.param(id, STEPS[id] ? idx(id) : st.v[id]), applyT = id => PONTE.param(id, +st.t[id]), applySw = id => PONTE.param(id, SW_OPTS[id].indexOf(st.sw[id]));
const applyMod = () => applyV('modWheel'), applyDetune = () => {}, applyLevels = () => {};
const keyDown = n => PONTE.manda({t:'on', n}), keyUp = n => PONTE.manda({t:'off', n});

`);
troca('  if (V) V.bend.offset.setTargetAtTime(bendVal, ctx.currentTime, 0.01);', "  PONTE.param('bend', bendVal);");
troca('setBend(0); setMod(st.v.modWheel);\n\n', '\n');     // quem dá os valores iniciais é o plugin
bloco('/* ---------- sequenciador (uma nota', '/* ---------- teclado na tela', '');
bloco('/* ---------- teclado do computador', '})();\n</script>', `window.addEventListener('blur', () => { for (const m of pointerKey.values()) keyUp(m); pointerKey.clear(); });
PONTE.escala(${LARGURA}, ${ALTURA});
PONTE.liga(m => {
  for (const k in m.p || {}) {
    const x = m.p[k];
    if (k === 'bend') setBend(x); else if (k in st.v) st.v[k] = STEPS[k] ? Math.round(x) / (STEPS[k] - 1) : x;
    else if (k in st.t) st.t[k] = x > .5; else if (SW_OPTS[k]) st.sw[k] = SW_OPTS[k][Math.round(x)];
  }
  if (m.p) { renders.forEach(r => r()); setMod(st.v.modWheel); updateOverload(); onToggle('power'); }
  for (const n of m.liga || []) markKey(n, true); for (const n of m.desliga || []) markKey(n, false);
});
`);
escreve(fecha(), process.argv[2]);
