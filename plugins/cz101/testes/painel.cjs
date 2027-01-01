// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { roda, assert } = require('../../comum/testes/painel.cjs');
roda('Monza CZ', 1890, 760, async t => {
  const { p, pega, recebe, params, estado } = t, lcd = () => p.locator('#lcd').innerText(), bt = id => p.locator(`.bt[data-id=${id}]`).click();
  await recebe({ t: 'carrega', p: { lineSel: 0, l1w0: 5, l1dcwR2: 33, vol: 0.5, portOn: 1, power: 1, hold: 0 }, estado: JSON.stringify({ banco: 'int', slot: 9, nome: 'MEU SOM', mod: true }), memorias: '' });
  assert.deepEqual(await pega(), []); assert.match(await lcd(), /INTERNAL.*10[\s\S]*MEU SOM/);
  await bt('dcw1e'); await bt('envUp'); assert.match(await lcd(), /STEP 2[\s\S]*RATE=33/);
  await bt('valUp'); await bt('valDn');                    // o Live manda todos os valores ao abrir; aqui só alguns, então o primeiro toque completa o resto
  // um toque em VALUE muda um parâmetro só
  await pega(); await bt('valUp'); let l = await pega(); assert.deepEqual(params(l).map(m => [m.k, m.v]), [['l1dcwR2', 34]]); assert.equal(l.filter(m => m.t === 'fim').length, 1);
  // automação do Live aparece no visor e não volta
  await recebe({ t: 'params', p: { l1dcwR2: 71 } }); assert.match(await lcd(), /RATE=71/); await recebe({ t: 'tique', liga: [60] }); assert.ok(await p.locator('[data-n="60"].on').count()); assert.deepEqual(await pega(), []);
  // escolher outro timbre manda só o que muda; gravar na memória guarda o banco
  await bt('preset'); await bt('n3'); l = await pega(); assert.ok(params(l).some(m => m.k === 'l1dcwR1' && m.v === 99)); assert.equal(estado(l).nome, 'CRISPY XYLOPHONE'); assert.ok(params(l).every(m => Number.isFinite(m.v)));
  await bt('write'); await bt('n4'); l = await pega(); assert.equal(JSON.parse(l.findLast(m => m.t === 'memorias').d).int[11].nome, 'CRISPY XYLOPHONE');
  await t.arrasta('#vol', 'vol', 0, 30); await t.teclado('#teclado .br');
  const r = await p.locator('#roda').boundingBox(); await p.mouse.move(r.x + 9, r.y + r.height / 2); await p.mouse.down(); await p.mouse.move(r.x + 9, r.y + 5); await p.mouse.up(); l = params(await pega()); assert.ok(l.some(m => m.v > 0.8) && l.at(-1).k === 'bend' && l.at(-1).v === 0);
  await bt('mix'); assert.deepEqual(params(await pega()).map(m => [m.k, m.v]), [['mix', 1]]);
  await p.locator('#power').click(); assert.ok(params(await pega()).some(m => m.k === 'power' && m.v === 0)); await p.locator('#power').click();
  await p.locator('#zerar').click(); await p.locator('#zerar').click(); l = await pega(); assert.match(await lcd(), /BRASS ENS\.1/); assert.ok(params(l).some(m => m.k === 'lineSel' && m.v === 2));
});
