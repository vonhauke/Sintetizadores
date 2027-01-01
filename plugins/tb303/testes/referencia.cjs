// Refaz referencia.json a partir de 303/index.html. Uso: node referencia.cjs
import('./cenarios.mjs').then(({ cenarios }) => require('../../comum/testes/referencia.cjs').gera({
  pagina: '303/index.html', cenarios, saida: __dirname + '/referencia.json',
  expoe: '{ st, mtof, trigger, closeGate, applyKnob, setWave, pilha: [], liga() { ensureAudio(); }, get V() { return V; }, get t() { return ctx.currentTime; } }',
  acao: (j, [c, a, b]) => {
    const f = j.V.osc.frequency, t = j.t;
    if (c === 'v') { if (a === 'wave') j.setWave(b ? 'square' : 'saw'); else { j.st.knobs[a] = b; j.applyKnob(a); } }
    else if (c === 'on') { f.cancelScheduledValues(t); if (j.pilha.length) f.setTargetAtTime(j.mtof(a), t, 0.02); else { f.setValueAtTime(j.mtof(a), t); j.trigger(t, b >= 110); } j.pilha.push(a); }
    else { const i = j.pilha.lastIndexOf(a), topo = i === j.pilha.length - 1; j.pilha.splice(i, 1); if (!j.pilha.length) j.closeGate(t); else if (topo) { f.cancelScheduledValues(t); f.setTargetAtTime(j.mtof(j.pilha.at(-1)), t, 0.02); } }
  },
}));
