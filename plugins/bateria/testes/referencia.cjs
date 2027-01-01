// Refaz referencia.json a partir de bateria/index.html. Uso: node referencia.cjs
import('./cenarios.mjs').then(({ cenarios }) => require('../../comum/testes/referencia.cjs').gera({
  pagina: 'bateria/index.html', cenarios, saida: __dirname + '/referencia.json',
  // o sorteio do ruído vira o de nos::Ruido, para as duas saídas poderem ser comparadas
  expoe: '{ liga() { ensureCtx(); let s = 22222; const r = Math.random; Math.random = () => { s = (Math.imul(s, 1664525) + 1013904223) >>> 0; return ((s | 0) / 2147483648 + 1) / 2; }; noiseBuffer(ctx); Math.random = r; }, maquina: i => setMachine(MACHINE_IDS[i]), muda: (v, p, x) => { state[v][p] = x; }, toca: id => trigger(VOICES.find(v => v.id === id), ctx.currentTime) }',
  acao: (j, [c, a, b, x]) => { if (c === 'm') j.maquina(a); else if (c === 'v') j.muda(a, b, x); else j.toca(a); },
}));
