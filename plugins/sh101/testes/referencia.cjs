// Refaz referencia.json a partir de 101/index.html. Uso: node referencia.cjs
import('./cenarios.mjs').then(({ cenarios }) => require('../../comum/testes/referencia.cjs').gera({
  pagina: '101/index.html', cenarios, saida: __dirname + '/referencia.json', pulso: true,
  expoe: '{ st, applyV, applySw, keyDown, keyUp, setBend, SW_OPTS, pulso: pump, liga() { ensureAudio(); } }',
  acao: (j, [c, a, b]) => {
    if (c === 'on') j.keyDown(a); else if (c === 'off') j.keyUp(a); else if (a === 'bend') j.setBend(b);
    else if (a in j.st.v) { j.st.v[a] = b; j.applyV(a); } else { const k = a === 'portaSw' ? 'porta' : a; j.st.sw[k] = j.SW_OPTS[k][b]; j.applySw(k); }
  },
}));
