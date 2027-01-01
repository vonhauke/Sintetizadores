// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { roda, assert } = require('../../comum/testes/painel.cjs');
roda('Monza 7', 2165, 950, async t => {
  const { p, pega, recebe, params, estado } = t, lcd = async () => (await p.locator('.lcd .ln').allInnerTexts()).join('\n'), kv = l => params(l).map(m => [m.k, m.v]);
  const bt = async id => { const b = await p.locator(`.bt[data-id=${id}]`).boundingBox(); await p.mouse.move(b.x + b.width / 2, b.y + b.height / 2); await p.mouse.down(); await p.mouse.up(); };
  const carrega = (v, estado = '', memorias = '') => recebe({ t: 'carrega', p: v, estado, memorias });
  // o Live manda todos os valores; aqui eles vêm da própria página
  await bt('b1'); const tudo = Object.fromEntries(kv(await pega())); assert.equal(Object.keys(tudo).length, 145 + 6);
  await bt('func'); await bt('b2'); await bt('si'); await bt('no'); Object.assign(tudo, Object.fromEntries(kv(await pega()))); assert.equal(tudo.mono, 0); assert.equal(Object.keys(tudo).length, 145 + 6 + 8 + 16);
  await carrega({ ...tudo, alg: 11, op3ol: 55, vol: 0.5, mono: 1, opOn2: 0 }, JSON.stringify({ banco: 'cart', cur: 4, nome: 'MEU SOM', editado: true, vel: 90 })); assert.deepEqual(await pega(), []); assert.match(await lcd(), /CARTRIDGE VOICE\s*\n\s*CRT05 MEU SOM/);
  // editar: um toque muda um parâmetro só
  await bt('edit'); assert.match(await lcd(), /ALG 12/); await bt('si'); let l = await pega(); assert.deepEqual(kv(l), [['alg', 12]]); assert.equal(l.filter(m => m.t === 'fim').length, 1);
  await bt('opsel'); await bt('b27'); assert.match(await lcd(), /55\s+OP3/); await recebe({ t: 'params', p: { op3ol: 71 } }); assert.match(await lcd(), /71\s+OP3/); await recebe({ t: 'tique', liga: [60] }); assert.ok(await p.locator('.br.on').count()); assert.deepEqual(params(await pega()), []);
  await t.arrasta('.vslider[aria-label="Data entry"]', 'op3ol', 0, 30); await t.arrasta('.vslider[aria-label=Volume]', 'vol', 0, 30);
  await bt('b2'); assert.deepEqual(kv(await pega()), [['opOn2', 1]]);
  // COMPARE manda a voz guardada e volta à editada; o projeto salvo no meio guarda as duas
  await bt('edit'); l = await pega(); assert.ok(kv(l).some(([k, v]) => k === 'alg' && v !== 12)); let s = estado(l); assert.ok(s.comp); assert.equal(s.edit.alg, 12);
  await carrega({ ...tudo }, JSON.stringify(s)); await bt('edit'); await bt('edit'); l = await pega(); assert.ok(kv(l).some(([k, v]) => k === 'alg' && v === 12));
  // gravar na memória 3 e chamar de volta
  await bt('store'); await bt('b3'); l = await pega(); assert.equal(JSON.parse(l.findLast(m => m.t === 'memorias').d).mem[2].alg, 12); await p.waitForTimeout(950); await bt('b2'); l = await pega(); assert.ok(params(l).length > 20 && params(l).every(m => Number.isFinite(m.v))); await bt('b3'); assert.ok(kv(await pega()).some(([k, v]) => k === 'alg' && v === 12));
  await t.teclado('.teclado .br');
  // KEY TRANSPOSE: a tecla escolhida não soa, só muda a transposição
  await bt('edit'); await bt('b31'); await pega(); await t.aperta('.teclado .br', 7); l = await pega(); assert.deepEqual(l.filter(m => m.t === 'on'), []); assert.deepEqual(kv(l), [['tr', 36]]); await bt('b7');
  for (const [nome, k] of [['Pitch bend', 'bend'], ['Modulation', 'wheel']]) { await pega(); const r = await p.locator(`.roda[aria-label="${nome}"]`).boundingBox(); await p.mouse.move(r.x + 9, r.y + r.height / 2); await p.mouse.down(); await p.mouse.move(r.x + 9, r.y + 5); await p.mouse.up(); l = params(await pega()); assert.ok(l.every(m => m.k === k) && l.some(m => m.v > 0.9)); if (k === 'bend') assert.equal(l.at(-1).v, 0); }
  await p.locator('#ctl-foot').fill('50'); assert.ok(kv(await pega()).some(([k, v]) => k === 'foot' && Math.abs(v - 50 / 99) < 1e-6)); await p.locator('#hold').click(); assert.deepEqual(kv(await pega()), [['hold', 1]]);
  await p.locator('#zerar').click(); await p.locator('#zerar').click(); l = kv(await pega()); for (const e of [['hold', 0], ['mono', 0], ['foot', 0]].filter(e => e[0] !== 'mono')) assert.ok(l.some(x => x[0] === e[0] && x[1] === e[1]), e[0]); assert.ok((await p.locator('.led7').count()));
});
