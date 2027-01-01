// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { roda, assert } = require('../../comum/testes/painel.cjs');
roda('Monza 8', 2580, 1130, async t => {
  const { p, pega, recebe, params, estado, val } = t;
  const bt = async id => { const b = await p.locator(`.bt[data-id=${id}]`).boundingBox(); await p.mouse.move(b.x + b.width / 2, b.y + b.height / 2); await p.mouse.down(); await p.mouse.up(); };
  const aceso = id => p.locator(`.bw:has([data-id=${id}]) .led.on`).count(), kv = l => params(l).map(m => [m.k, m.v]);
  await recebe({ t: 'carrega', p: { ucut: 3.3, lcut: 9, keyMode: 1, split: 60, volume: 6, arpMode: 0, arpRange: 4, uassign: 0, lassign: 0, power: 1 }, estado: JSON.stringify({ edit: 1, num: { u: 5, l: 19 } }), memorias: '' });
  assert.deepEqual(await pega(), []); assert.equal(await val('VCF CUT OFF FREQ'), 9); assert.ok(await aceso('km1') && await aceso('pl'));
  await t.arrasta('[data-ctl=cut]', 'lcut', 0, 20); await bt('pu'); assert.equal(await val('VCF CUT OFF FREQ'), 3.3); assert.equal(estado(await pega()).edit, 0); await t.arrasta('[data-ctl=cut]', 'ucut'); await t.arrasta('[data-ctl=volume]', 'volume');
  await recebe({ t: 'params', p: { ucut: 7.25, arpMode: 2 } }); assert.ok(Math.abs(await val('VCF CUT OFF FREQ') - 7.3) < 0.06); assert.ok(await aceso('am2')); await recebe({ t: 'tique', liga: [60] }); assert.ok(await p.locator('.br.on').count()); assert.deepEqual(await pega(), []);
  // ligar o arpejador põe RANGE 4 e POLY 2, como no aparelho
  await bt('ar1'); await pega(); await bt('am1'); assert.deepEqual(kv(await pega()).sort(), [['arpMode', 1], ['arpRange', 4], ['lassign', 1], ['uassign', 1]]);
  // gravar e chamar um patch: chamar manda só o que muda
  await bt('write'); await bt('n1'); await bt('n1'); let l = await pega(); const mem = JSON.parse(l.findLast(m => m.t === 'memorias').d); assert.ok(Math.abs(mem.mem[0].cut - 7.25) < 1e-6); assert.deepEqual(params(l), []);
  await bt('n1'); await bt('n6'); l = await pega(); assert.ok(params(l).some(m => m.k === 'uassign' && m.v === 2)); assert.ok(params(l).every(m => m.k[0] === 'u')); await bt('n1'); await bt('n1'); assert.ok(params(await pega()).some(m => m.k === 'ucut' && Math.abs(m.v - 7.25) < 1e-6));
  await bt('save'); l = await pega(); const fita = l.find(m => m.t === 'salvaArquivo'); assert.equal(JSON.parse(fita.d).mem.length, 64);
  await bt('load'); assert.ok((await pega()).some(m => m.t === 'abreArquivo')); const d = JSON.parse(fita.d); d.mem[2].cut = 1; await recebe({ t: 'arquivo', d: JSON.stringify(d) }); await pega(); await bt('n1'); await bt('n3'); assert.ok(params(await pega()).some(m => m.k === 'ucut' && m.v === 1));
  // segurar SPLIT e tocar uma tecla muda o ponto de divisão
  { const b = await p.locator('.bt[data-id=km1]').boundingBox(); await p.mouse.move(b.x + 8, b.y + 8); await p.mouse.down(); await p.evaluate(() => { const k = document.querySelector('[data-n="48"]'), r = k.getBoundingClientRect(); k.parentNode.setPointerCapture = () => {}; k.dispatchEvent(new PointerEvent('pointerdown', { bubbles: true, pointerId: 9, clientX: r.x + 3, clientY: r.bottom - 5 })); }); l = await pega(); await p.mouse.up(); assert.ok(params(l).some(m => m.k === 'split' && m.v === 48)); }
  await t.teclado('#teclado .br');
  await bt('tuneBt'); assert.ok((await pega()).some(m => m.t === 'tune')); await bt('lfoBt'); assert.deepEqual(kv(await pega()), [['lfoBtn', 1], ['lfoBtn', 0]]);
  { const b = await p.locator('#bender').boundingBox(); await p.mouse.move(b.x + b.width / 2, b.y + b.height / 2); await p.mouse.down(); await p.mouse.move(b.x + b.width, b.y + 5); await p.mouse.up(); l = params(await pega()); assert.ok(l.some(m => m.v > 0.9) && l.at(-1).k === 'bend' && l.at(-1).v === 0); }
  await p.locator('#power').click(); assert.deepEqual(kv(await pega()), [['power', 0]]); await p.locator('#power').click();
  await p.locator('#zerar').click(); await p.locator('#zerar').click(); l = await pega(); assert.equal(await val('VCF CUT OFF FREQ'), 7); assert.ok(params(l).some(m => m.k === 'keyMode' && m.v === 0)); assert.ok(!l.some(m => m.t === 'memorias'));
});
