// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { roda, assert } = require('../../comum/testes/painel.cjs');
roda('Monza 2600', 2024, 1298, async t => {
  const { p, pega, recebe, params, estado, val } = t;
  await recebe({ t: 'carrega', p: { ff: 0.7300000190734863, preRange: 2, tuneOn: 0, hold: 1, power: 0 }, estado: JSON.stringify({ cabos: [['adsr', 'fc2'], ['mult1', 'swA'], ['gate', 'lixo']] }), memorias: '' });
  assert.deepEqual(await pega(), []);                       // o que o plugin mandou não volta como alteração
  assert.equal(await val('VCF INITIAL FILTER FREQUENCY'), 0.73); assert.equal(await p.locator('#hold').getAttribute('aria-pressed'), 'true');
  assert.equal(await p.locator('#cabos .capa').count(), 2); assert.equal(await p.locator('.led.on').count(), 0); assert.equal(await p.locator('.passo, [id^=seq-]').count(), 0);
  await recebe({ t: 'params', p: { ff: 0.2, power: 1 } }); await recebe({ t: 'tique', liga: [60] });
  assert.equal(await val('VCF INITIAL FILTER FREQUENCY'), 0.2); assert.equal(await p.locator('.led.on').count(), 1); assert.ok(await p.locator('[data-n="60"].on').count()); assert.deepEqual(await pega(), []);
  await t.arrasta('[data-k=ff]', 'ff', 40, 0); await t.arrasta('[data-k=atk]', 'atk');
  await p.locator('[data-j=noise]').click(); await p.locator('[data-j=fa1]').click(); assert.deepEqual(estado(await pega()).cabos, [['adsr', 'fc2'], ['mult1', 'swA'], ['noise', 'fa1']]);
  await p.locator('#sem-cabos').click(); assert.deepEqual(estado(await pega()).cabos, []);
  await t.teclado();
  await t.aperta('#manual-start'); assert.deepEqual((await pega()).filter(m => m.t === 'manual').map(m => m.v), [1, 0]);
  await p.locator('#power').click(); await p.locator('#power').click(); assert.deepEqual(params(await pega()).map(m => [m.k, m.v]), [['power', 0], ['power', 1]]);
  await p.locator('#zerar').click(); await p.locator('#zerar').click(); const l = params(await pega()); assert.equal(new Set(l.map(m => m.k)).size, 69); assert.equal(l.findLast(m => m.k === 'ff').v, 0.45); assert.ok(!l.some(m => m.k === 'deriva'));
});
