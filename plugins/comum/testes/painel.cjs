// Abre o painel gerado no Chromium com o plugin simulado. Uso nos testes: const t = await abre(largura, altura); ... await t.fim();
const { chromium } = require('playwright'), assert = require('node:assert/strict'), path = require('node:path');
exports.assert = assert;
exports.roda = async (nome, largura, altura, corpo) => {
  try {
    const nav = await chromium.launch(), p = await nav.newPage({ viewport: { width: Math.round(largura * 0.7), height: Math.round(altura * 0.7) } });
    const erros = []; p.on('pageerror', e => erros.push(e.message));
    await p.addInitScript(() => { window.enviadas = []; const o = {}; window.__JUCE__ = { backend: { emitEvent: (n, m) => window.enviadas.push(m), addEventListener: (n, f) => { o[n] = f; } } }; window.recebe = m => o.plugin(m); });
    await p.goto('file://' + path.resolve(process.argv[2]) + '/index.html');
    const t = { p,
      pega: async (ms = 60) => { await p.waitForTimeout(ms); return p.evaluate(() => window.enviadas.splice(0)); },
      recebe: m => p.evaluate(x => window.recebe(x), m),
      params: l => l.filter(m => m.t === 'p'),
      estado: l => JSON.parse(l.findLast(m => m.t === 'estado').d),
      val: nome => p.locator(`[role=slider][aria-label="${nome}"]`).getAttribute('aria-valuenow').then(Number),
      async aperta(sel, n = 0) { const b = await p.locator(sel).nth(n).boundingBox(); await p.mouse.move(b.x + b.width / 2, b.y + b.height * 0.9); await p.mouse.down(); await p.mouse.up(); },
      // arrasta um controle: vários valores do mesmo parâmetro e um só fim de gesto, no final
      async arrasta(sel, k, dx = 0, dy = -40) {
        await t.pega(); const b = await p.locator(sel).first().boundingBox(), x = b.x + b.width / 2, y = b.y + b.height / 2;
        await p.mouse.move(x, y); await p.mouse.down(); await p.mouse.move(x + dx / 2, y + dy / 2); await p.mouse.move(x + dx, y + dy); await p.waitForTimeout(50); await p.mouse.up();
        const l = await t.pega(), ps = t.params(l); assert.ok(ps.length >= 2 && ps.every(m => m.k === k), `${k}: ${JSON.stringify(ps)}`);
        assert.equal(l.filter(m => m.t === 'fim').length, 1); assert.ok(l.findIndex(m => m.t === 'fim') > l.findLastIndex(m => m.t === 'p')); return ps;
      },
      // uma tecla da tela manda um on e um off da mesma nota; o teclado do computador não manda nada
      async teclado(sel = '.tecl .br', n = 10) {
        await t.pega(); await t.aperta(sel, n); const l = await t.pega(), on = l.filter(m => m.t === 'on'), off = l.filter(m => m.t === 'off');
        assert.equal(on.length, 1); assert.equal(off.length, 1); assert.equal(on[0].n, off[0].n);
        for (const k of ['a', 'z', 'k', ' ']) await p.keyboard.press(k); assert.deepEqual((await t.pega()).filter(m => m.t === 'on'), []);
      },
    };
    assert.ok((await t.pega()).some(m => m.t === 'pronto'), 'a página avisou que está pronta: ' + erros.join());
    const f = await p.evaluate(() => { const r = document.querySelector('.wrap').getBoundingClientRect(); return [r.right - innerWidth, r.bottom - innerHeight, document.body.scrollWidth]; });
    assert.ok(f[1] <= 1 && f[1] > -25, 'altura: sobra ' + f[1]); assert.ok(f[0] <= 1, 'largura: sobra ' + f[0]);
    await corpo(t);
    if (process.argv[3]) await p.screenshot({ path: process.argv[3] });
    assert.deepEqual(erros, []); await nav.close(); console.log(`painel ${nome}: tudo certo`);
  } catch (e) { console.error(e); process.exit(1); }
};
