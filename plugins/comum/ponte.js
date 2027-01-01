// Liga o painel (página web) ao plugin em C++. Carregado antes do script da página.
// Página -> plugin: evento 'painel' {t: ...}. Plugin -> página: evento 'plugin' {t: ...}.
window.PONTE = (() => {
  'use strict';
  const nativo = window.__JUCE__ && window.__JUCE__.backend;
  const emite = m => { if (nativo) nativo.emitEvent('painel', m); };
  let apertado = false, recebendo = false, mexeu = false;
  const atual = {}, guardado = {};         // o que o plugin já tem: valores dos parâmetros e textos salvos
  const fim = () => { if (mexeu) { mexeu = false; emite({ t: 'fim' }); } };
  // um gesto de automação dura enquanto o ponteiro estiver apertado
  window.addEventListener('pointerdown', () => { apertado = true; }, true);
  for (const ev of ['pointerup', 'pointercancel']) window.addEventListener(ev, () => { apertado = false; setTimeout(fim, 0); }, true);
  window.addEventListener('contextmenu', e => e.preventDefault());
  // clicar num botão não o deixa com o foco: senão a barra de espaço o apertaria de novo em vez de ir para o Live
  window.addEventListener('mousedown', e => { if (e.target.closest && e.target.closest('button')) e.preventDefault(); }, true);

  function param(k, v) { if (recebendo) return; atual[k] = +v; mexeu = true; emite({ t: 'p', k, v: +v }); if (!apertado) setTimeout(fim, 0); }
  function escala(largura, altura) {       // a janela tem proporção fixa; o painel é desenhado num tamanho só e ampliado
    const f = () => { document.body.style.transform = `scale(${Math.min(innerWidth / largura, innerHeight / altura)})`; };
    window.addEventListener('resize', f); f();
  }
  return {
    param, emite, escala,
    params(o) { for (const k in o) param(k, o[k]); },
    difere(o) { for (const k in o) if (!(Math.abs(atual[k] - o[k]) < 1e-5)) param(k, o[k]); },   // só o que mudou
    manda(m) { if (m.t === 'ps') this.params(m.p); else emite(m); },
    // faz as vezes do localStorage: o que a página guardaria no navegador vai para o projeto do Live
    armazem: { getItem: () => null, setItem(k, v) { if (recebendo || guardado[k] === v) return; guardado[k] = v; emite({ t: k.endsWith(':patches') ? 'memorias' : 'estado', d: v }); } },
    liga(receptor) {
      if (nativo) nativo.addEventListener('plugin', m => {
        if (m.p) Object.assign(atual, m.p);
        if (m.t === 'carrega') for (const k in guardado) delete guardado[k];
        recebendo = true; try { receptor(m); } finally { recebendo = false; } });
      emite({ t: 'pronto' });
    },
  };
})();
