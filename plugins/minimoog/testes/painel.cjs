// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { roda, assert } = require('../../comum/testes/painel.cjs');
roda('Monza D', 1580, 1106, async t => {
  const { p, pega, recebe, params, val } = t, kv = l => params(l).map(m => [m.k, m.v]);
  await recebe({ t: 'carrega', p: { cutoff: .8, w1: 4, modA: 1, onN: 1, modWheel: .3, hold: 1, bend: 0 }, estado: '', memorias: '' }); assert.deepEqual(await pega(), []);
  assert.equal(await val('Cutoff frequency'), 80); assert.equal(await p.locator('[aria-label=Waveform]').first().getAttribute('aria-valuetext'), 'Retangular larga'); assert.equal(await val('Roda de modulação'), 30); assert.equal(await p.locator('[aria-label=Hold]').getAttribute('aria-pressed'), 'true');
  await t.arrasta('[aria-label=Emphasis]', 'emph'); assert.ok((await t.arrasta('[aria-label=Waveform]', 'w1', 0, 60)).every(m => Number.isInteger(m.v)));
  await p.locator('[aria-label="A-440"]').click(); assert.deepEqual(kv(await pega()), [['a440', 1]]);
  await t.teclado('.key.w', 5); await recebe({ t: 'tique', liga: [60] }); assert.equal(await p.locator('.key.down').count(), 1); await recebe({ t: 'tique', desliga: [60] });
  const b = await p.locator('[aria-label="Roda de pitch"]').boundingBox(); await p.mouse.move(b.x + 5, b.y + b.height / 2); await p.mouse.down(); await p.mouse.move(b.x + 5, b.y); await p.mouse.up(); const l = params(await pega()); assert.ok(l.some(m => m.v > .9) && l.at(-1).k === 'bend' && l.at(-1).v === 0);
  await p.locator('#reset-panel').click(); const z = Object.fromEntries(kv(await pega())); assert.equal(z.w1, 2); assert.equal(z.cutoff, .55); assert.equal(z.hold, 0); assert.equal(z.modB, 1); assert.equal(await val('Cutoff frequency'), 55);
});
