// Toca os cenários na página de verdade, dentro do Chromium, e guarda os níveis. Só é preciso quando a página muda; exige o Playwright.
// expoe: o que tirar de dentro do script da página. prepara/acao rodam na página: acao(j, [comando, ...]) faz o mesmo que o comando do render.
const { chromium } = require('playwright'), fs = require('node:fs'), path = require('node:path');
exports.gera = async ({ pagina, expoe, acao, cenarios, saida, pulso }) => {
  const { niveis, FS } = await import('./espectro.mjs'), raiz = path.join(__dirname, '../../..'), arq = path.join(raiz, pagina);
  const html = fs.readFileSync(arq, 'utf8').replace(/ctx\.currentTime \+ 0\.005/g, 'ctx.currentTime').replace(/\}\)\(\);\s*<\/script>/, `;window.__j = ${expoe};\n})();\n</script>`).replace(/<script src="\.\.\/voltar\.js"><\/script>/, '');
  const nav = await chromium.launch(), fila = [...cenarios], ref = {};
  await Promise.all([0, 1, 2, 3].map(async () => {
    const p = await nav.newPage(); p.on('pageerror', e => { console.error(e.message); process.exitCode = 1; });
    for (let c; (c = fila.shift());) {
      const blocos = c.passos.reduce((s, q) => s + (q[0] === 'r' ? q[1] : 0), 0), n = blocos * 128 + 8192;
      await p.goto('about:blank');
      await p.evaluate(n => { const O = window.OfflineAudioContext; window.setInterval = () => 0; window.requestAnimationFrame = () => 0; window.AudioContext = class extends O { constructor() { super(1, n, 48000); window.__c = this; } get state() { return 'running'; } resume() { return Promise.resolve(); } }; window.__segue = c => O.prototype.resume.call(c); }, n);
      await p.evaluate(h => { document.open(); document.write(h); document.close(); }, html);
      const b64 = await p.evaluate(async ({ passos, acao, pulso }) => {
        const faz = new Function('return ' + acao)(), j = window.__j; j.liga(); const c = window.__c; let t = 0; const em = new Map();
        const add = (b, f) => { if (!em.has(b)) em.set(b, []); em.get(b).push(f); };
        for (const q of passos) { if (q[0] === 'r') { if (pulso) for (let k = 0; k < q[1]; k += 8) add(t + k, () => j.pulso()); t += q[1]; } else add(t, () => faz(j, q)); }
        for (const [b, l] of em) { if (b === 0) l.forEach(f => f()); else c.suspend(b * 128 / 48000).then(() => { l.forEach(f => f()); window.__segue(c); }); }
        const x = (await c.startRendering()).getChannelData(0); let s = ''; const u = new Uint8Array(x.buffer, x.byteOffset, x.byteLength); for (let i = 0; i < u.length; i += 32768) s += String.fromCharCode(...u.subarray(i, i + 32768)); return btoa(s);
      }, { passos: c.passos, acao: acao.toString(), pulso });
      const u = Uint8Array.from(Buffer.from(b64, 'base64')), x = new Float32Array(u.buffer); ref[c.nome] = niveis(x.subarray(0, blocos * 128), c.ruido); if (process.env.BRUTO) fs.writeFileSync(path.join(process.env.BRUTO, c.nome.replace(/\W+/g, '_') + '.f32'), Buffer.from(u));
    }
  }));
  await nav.close(); fs.writeFileSync(saida, '{\n' + cenarios.map(c => JSON.stringify(c.nome) + ':' + JSON.stringify(ref[c.nome])).join(',\n') + '\n}\n'); console.log(`${cenarios.length} cenários gravados`);
};
