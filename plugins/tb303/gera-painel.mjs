// Gera a página do plugin a partir de 303/index.html, sem alterar a original.
// Uso: node gera-painel.mjs <pasta de saída>
import { abre, escreve } from '../comum/painel.mjs';
const LARGURA = 1200, ALTURA = 400;                        // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha } = abre('303/index.html');
moldura('Clone da TB-303', 'Monza 303', LARGURA, ALTURA, `.dica{margin:0;padding:10px 26px 14px;text-align:center;font-size:.95rem;color:var(--print-sub)}
`);
// sem a grade: as notas vêm do Live
bloco('    <div class="strip keys">', '  </section>', '    <p class="dica">Notas ligadas deslizam (slide). Notas com velocidade 110 ou mais ganham acento.</p>\n');
troca('      <div id="knobs-tempo"></div>\n', '');
bloco('const P = (note, oct=0', 'const mtof', '');
// estado e áudio passam para o plugin
bloco('/* ---------- estado e persistência', '/* ---------- controles ----------', `const st = {knobs:Object.assign({}, DEFAULT_KNOBS), wave:'saw'}, pinta = {};
const save = () => {}, applyKnob = id => PONTE.param(id, st.knobs[id]);

`);
troca("  attachDrag(k, () => st.knobs[cfg.id], set);", "  pinta[cfg.id] = render; attachDrag(k, () => st.knobs[cfg.id], set);");
bloco("makeKnob(document.getElementById('knobs-tempo')", '\n// seletor de forma', '');
troca("  if (V) V.osc.type = w === 'square' ? 'square' : 'sawtooth';", "  PONTE.param('wave', +(w === 'square'));");
bloco('/* ---------- grade do sequenciador', '})();\n</script>', `PONTE.escala(${LARGURA}, ${ALTURA});
PONTE.liga(m => {
  for (const k in m.p || {}) { if (k === 'wave') { st.wave = m.p[k] > .5 ? 'square' : 'saw'; renderWave(); } else if (pinta[k]) { st.knobs[k] = m.p[k]; pinta[k](); } }
});
`);
escreve(fecha(), process.argv[2]);
