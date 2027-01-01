// Refaz referencia.json a partir de minimoog/index.html. Uso: node referencia.cjs
import('./cenarios.mjs').then(({ cenarios }) => require('../../comum/testes/referencia.cjs').gera({
  pagina: 'minimoog/index.html', cenarios, saida: __dirname + '/referencia.json',
  expoe: '{ st, applyV, applyT, applySw, keyDown, keyUp, setBend, SW_OPTS, STEPS, liga() { ensureAudio(); } }',
  acao: (j, [c, a, b]) => {
    if (c === 'on') j.keyDown(a); else if (c === 'off') j.keyUp(a); else if (a === 'bend') j.setBend(b);
    else if (a in j.st.v) { j.st.v[a] = a in j.STEPS ? b / 5 : b; j.applyV(a); } else if (a in j.st.t) { j.st.t[a] = !!b; j.applyT(a); } else { j.st.sw[a] = j.SW_OPTS[a][b]; j.applySw(a); }
  },
}));
