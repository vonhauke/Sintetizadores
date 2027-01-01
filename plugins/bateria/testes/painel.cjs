// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { roda, assert } = require('../../comum/testes/painel.cjs');
import('./tabela.mjs').then(({ maquinas, ordem }) => roda('Monza Drums', 1320, 900, async t => {
  const { p, pega, recebe, params, estado } = t, kv = l => params(l).map(m => [m.k, m.v]), base = { maquina: 0, swing: 0, run: 1 };
  for (const m of ordem) for (const v of maquinas[m].voices) for (const q of v.params) base[`v${m}_${v.id}_${q.id}`] = q.val;
  const passo = (v, i) => p.locator('#grid .step').nth(v * 16 + i), cabe = async () => { const f = await p.evaluate(() => { const c = document.querySelector('.cabinet').getBoundingClientRect(); return [...document.querySelectorAll('.step,.ctl,.transport>*,.label')].filter(e => { const r = e.getBoundingClientRect(); return r.bottom > c.bottom - 2 || r.right > c.right - 2; }).length + [...document.querySelectorAll('.ctl')].filter(e => e.getBoundingClientRect().right > document.querySelector('.voice').getBoundingClientRect().right).length; }); assert.equal(f, 0, 'controles fora do gabinete'); };
  await recebe({ t: 'carrega', p: base, estado: '', memorias: '' }); let l = await pega(); assert.deepEqual(l.map(m => m.t), ['pronto2']); await cabe();
  await t.arrasta('#controls .rk', 'v808_bd_start'); await pega();
  await t.arrasta('.transport .rk', 'swing'); await recebe({ t: 'params', p: { swing: 20, v808_bd_decay: 900 } }); assert.equal(await p.locator('#swing-out').innerText(), '20 %'); assert.match(await p.locator('#controls').innerText(), /900 ms/); assert.deepEqual(await pega(), []);
  // um passo: toca a peça e guarda a batida
  await passo(0, 1).click(); l = await pega(); assert.deepEqual(l.filter(m => m.t === 'toca').map(m => m.i), [0]); assert.equal(estado(l).m808.bd[0], 1089 | 2); await p.keyboard.press(' '); assert.deepEqual(await pega(), []);
  const a = await passo(1, 0).boundingBox(), b = await passo(1, 3).boundingBox(); await p.mouse.move(a.x + 5, a.y + 9); await p.mouse.down(); await p.mouse.move(b.x + 5, b.y + 9, { steps: 4 }); await p.mouse.up(); assert.equal(estado(await pega()).m808.sd[0] & 15, 15);
  await p.locator('.ms.mute').nth(1).click(); await p.locator('.ms.solo').nth(0).click(); let e = estado(await pega()); assert.deepEqual([e.m808.sd[1], e.m808.bd[2]], [1, 1]); await p.locator('.ms.solo').nth(0).click(); await pega();
  await passo(1, 8).click(); assert.ok(!(await pega()).some(m => m.t === 'toca'), 'peça em mute não toca');
  // o Live tocando: passo aceso, tempo, peça acesa e nada de prévia
  await recebe({ t: 'tique', toca: 1, bpm: 97.5, passo: 5, liga: [6] }); assert.equal(await p.locator('.step.now').count(), 10); assert.match(await p.locator('#bpm-out').innerText(), /^97,5 bpm$/i); assert.equal(await p.locator('.name.toca').count(), 1);
  await passo(0, 2).click(); assert.ok(!(await pega()).some(m => m.t === 'toca')); await recebe({ t: 'tique', toca: 0, desliga: [6] }); assert.equal(await p.locator('.step.now').count(), 0);
  await p.locator('#play').click(); assert.deepEqual(kv(await pega()), [['run', 0]]); await recebe({ t: 'params', p: { run: 1 } }); assert.match(await p.locator('#play').innerText(), /ligados/i);
  // digitar um valor
  await p.locator('#controls output').first().click(); await p.keyboard.type('210'); await p.keyboard.press('Enter'); assert.ok(kv(await pega()).some(x => x.join() === 'v808_bd_start,210'));
  // as outras máquinas cabem na janela, pela página e pela automação
  for (const [i, m] of ordem.entries()) { await p.locator(`.mbtn[data-m="${m}"]`).click(); l = await pega(); if (i) assert.deepEqual(kv(l), [['maquina', i]]); for (const v of maquinas[m].voices) { await p.locator('.name', { hasText: new RegExp('^' + v.name + '$') }).click(); await cabe(); } if (process.argv[3]) await p.screenshot({ path: process.argv[3].replace('.png', `-${m}.png`) }); }
  await t.arrasta('#controls input[type=range]', 'v707_rd_tune', 60, 0);
  await recebe({ t: 'params', p: { maquina: 1 } }); assert.equal(await p.locator('.mbtn[aria-pressed=true]').innerText(), '909'); assert.deepEqual(await pega(), []);
  // projeto salvo volta igual; limpar e restaurar
  e.m909.bd = [3, 0, 0]; await recebe({ t: 'carrega', p: { ...base, maquina: 1, v909_bd_start: 333 }, estado: JSON.stringify(e), memorias: '' }); assert.equal(await p.locator('.step.on').count(), 2 + 2 + 4 + 4); await p.locator('.name').first().click(); assert.match(await p.locator('#controls').innerText(), /333 Hz/); await pega();
  await p.locator('#clear').click(); e = estado(await pega()); assert.ok(Object.values(e.m909).every(x => !x[0]) && e.m808.bd[0]);
  await p.locator('#reset').click(); assert.deepEqual(await pega(), []); await p.locator('#reset').click(); l = await pega(); assert.deepEqual(kv(l), [['v909_bd_start', 260]]); assert.equal(estado(l).m909.bd[0], 4369);
  for (const ruim of ['{x', '{"m808":{"bd":5}}', '{"m808":3}']) await recebe({ t: 'carrega', p: base, estado: ruim, memorias: '' });
}));
