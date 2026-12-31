// Liga o painel (página web) ao plugin em C++. Carregado antes do script da página.
// Página -> plugin: evento 'painel' {t: ...}. Plugin -> página: evento 'plugin' {t: ...}.
window.PONTE = (() => {
  'use strict';
  const nativo = window.__JUCE__ && window.__JUCE__.backend;
  const emite = m => { if (nativo) nativo.emitEvent('painel', m); };
  let apertado = false, recebendo = false, mexeu = false;
  const fim = () => { if (mexeu) { mexeu = false; emite({ t: 'fim' }); } };
  // um gesto de automação dura enquanto o ponteiro estiver apertado
  window.addEventListener('pointerdown', () => { apertado = true; }, true);
  for (const ev of ['pointerup', 'pointercancel']) window.addEventListener(ev, () => { apertado = false; setTimeout(fim, 0); }, true);
  window.addEventListener('contextmenu', e => e.preventDefault());

  function param(k, v) { if (recebendo) return; mexeu = true; emite({ t: 'p', k, v: +v }); if (!apertado) setTimeout(fim, 0); }
  function escala(largura, altura) {       // a janela tem proporção fixa; o painel é desenhado num tamanho só e ampliado
    const f = () => { document.body.style.transform = `scale(${Math.min(innerWidth / largura, innerHeight / altura)})`; };
    window.addEventListener('resize', f); f();
  }
  return {
    param, emite, escala,
    params(o) { for (const k in o) param(k, o[k]); },
    manda(m) { if (m.t === 'ps') this.params(m.p); else emite(m); },
    // faz as vezes do localStorage: o que a página guardaria no navegador vai para o projeto do Live
    armazem: { getItem: () => null, setItem(k, v) { if (!recebendo) emite({ t: k.endsWith(':patches') ? 'memorias' : 'estado', d: v }); } },
    liga(receptor) {
      if (nativo) nativo.addEventListener('plugin', m => { recebendo = true; try { receptor(m); } finally { recebendo = false; } });
      emite({ t: 'pronto' });
    },
  };
})();
