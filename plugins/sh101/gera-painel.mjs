// Gera a página do plugin a partir de 101/index.html, sem alterar a original.
// Uso: node gera-painel.mjs <pasta de saída>
import { abre, escreve } from '../comum/painel.mjs';
const LARGURA = 1360, ALTURA = 788;                        // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha } = abre('101/index.html');
moldura('Clone do SH-101', 'Monza 101', LARGURA, ALTURA, '.kb-nav{display:none!important}\n');
// sem sequenciador nem Tempo: o arpejador segue o andamento do Live
bloco('      <div class="group">\n        <p class="cluster-title">Sequencer</p>', '      <div class="group">\n        <p class="cluster-title">Arpeggio</p>', '');
troca('      <div class="cluster" id="c-tempo"></div>\n', ''); troca('      <div class="seqinfo" id="seqinfo" aria-live="polite"></div>\n', '');
bloco("const tempoWrap = makeCtl", "makeCtl($('s-mod'), 'fader', 'lfoRate'", '');
// estado, áudio e lógica de notas passam para o plugin
bloco('/* ---------- estado e persistência', '/* ---------- controles genéricos', `const st = {v:Object.assign({}, DEF), sw:Object.assign({}, DEF_SW), hold:false}, pintaV = {}, keyEls = {};
const save = () => {}, ensureAudio = () => {}, nomeSw = id => id === 'porta' ? 'portaSw' : id;
const applyV = id => PONTE.param(id, st.v[id]), applySw = id => PONTE.param(nomeSw(id), SW_OPTS[id].indexOf(st.sw[id]));
const keyDown = n => PONTE.manda({t:'on', n}), keyUp = n => PONTE.manda({t:'off', n});

`);
troca('  attachDrag(el, () => st.v[id], set);', '  pintaV[id] = render; attachDrag(el, () => st.v[id], set);');
bloco('/* ---------- sequenciador e hold', '/* ---------- bender', `const holdBtn = $('hold'), pintaHold = () => holdBtn.setAttribute('aria-pressed', st.hold);
holdBtn.addEventListener('click', () => { st.hold = !st.hold; pintaHold(); PONTE.param('hold', +st.hold); });

`);
troca("  if (V) V.bender.offset.setTargetAtTime(bendVal, ctx.currentTime, 0.01);", "  PONTE.param('bend', bendVal);");
bloco('/* ---------- teclado do computador', '})();\n</script>', `window.addEventListener('blur', () => { for (const m of pointerKey.values()) keyUp(m); pointerKey.clear(); });
PONTE.escala(${LARGURA}, ${ALTURA});
PONTE.liga(m => {
  for (const k in m.p || {}) {
    const x = m.p[k], s = k === 'portaSw' ? 'porta' : k;
    if (k === 'hold') { st.hold = x > .5; pintaHold(); } else if (k === 'bend') setBend(x);
    else if (pintaV[k]) { st.v[k] = x; pintaV[k](); } else if (SW_OPTS[s]) { st.sw[s] = SW_OPTS[s][Math.round(x)]; swRenderers[s](); }
  }
  for (const n of m.liga || []) markKey(n, true); for (const n of m.desliga || []) markKey(n, false);
});
`);
escreve(fecha(), process.argv[2]);
