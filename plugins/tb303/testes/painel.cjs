// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { roda, assert } = require('../../comum/testes/painel.cjs');
roda('Monza 303', 1200, 400, async t => {
  const { p, pega, recebe, params, val } = t;
  await recebe({ t: 'carrega', p: { cutoff: .8, wave: 1, volume: .5 }, estado: '', memorias: '' }); assert.deepEqual(await pega(), []);
  assert.equal(await val('Cut off freq'), 80); assert.equal(await p.locator('[data-wave=square]').getAttribute('aria-checked'), 'true');
  await t.arrasta('[aria-label=Resonance]', 'reso'); await t.arrasta('[aria-label=Volume]', 'volume');
  await p.locator('[data-wave=saw]').click(); assert.deepEqual(params(await pega()).map(m => [m.k, m.v]), [['wave', 0]]);
});
