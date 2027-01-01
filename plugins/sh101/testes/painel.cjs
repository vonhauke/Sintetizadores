// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { roda, assert } = require('../../comum/testes/painel.cjs');
roda('Monza 101', 1360, 788, async t => {
  const { p, pega, recebe, params, val } = t, kv = l => params(l).map(m => [m.k, m.v]);
  await recebe({ t: 'carrega', p: { vcfFreq: .8, arp: 2, portaSw: 2, porta: .4, hold: 1, bend: 0 }, estado: '', memorias: '' }); assert.deepEqual(await pega(), []);
  assert.equal(await val('Freq'), 80); assert.equal(await p.locator('#c-arp [data-opt=ud]').getAttribute('aria-checked'), 'true'); assert.equal(await p.locator('#c-porta [data-opt=auto]').getAttribute('aria-checked'), 'true'); assert.equal(await p.locator('#hold').getAttribute('aria-pressed'), 'true');
  await t.arrasta('[aria-label=Res]', 'vcfRes'); await t.arrasta('[aria-label=Portamento]', 'porta');
  await p.locator('#c-porta [data-opt=on]').click(); await p.locator('#hold').click(); assert.deepEqual(kv(await pega()), [['portaSw', 0], ['hold', 0]]);
  await t.teclado('.key.w', 5); await recebe({ t: 'tique', liga: [60] }); assert.equal(await p.locator('.key.down').count(), 1); await recebe({ t: 'tique', desliga: [60] }); assert.equal(await p.locator('.key.down').count(), 0);
  const b = await p.locator('#bender').boundingBox(); await p.mouse.move(b.x + b.width / 2, b.y + 5); await p.mouse.down(); await p.mouse.move(b.x + b.width, b.y + 5); await p.mouse.up(); const l = params(await pega()); assert.ok(l.some(m => m.v > .9) && l.at(-1).k === 'bend' && l.at(-1).v === 0);
});
