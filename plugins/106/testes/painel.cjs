// Confere no Chromium a conversa entre o painel gerado e o plugin (aqui simulado).
// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { chromium } = require('playwright'), assert = require('node:assert/strict');
(async () => {
  const nav = await chromium.launch(), p = await nav.newPage({ viewport: { width: 1155, height: 512 } });
  const erros = []; p.on('pageerror', e => erros.push(e.message));
  await p.addInitScript(() => { window.enviadas = []; const o = {}; window.__JUCE__ = { backend: { emitEvent: (n, m) => window.enviadas.push(m), addEventListener: (n, f) => { o[n] = f; } } }; window.recebe = m => o.plugin(m); });
  await p.goto('file://' + require('node:path').resolve(process.argv[2]) + '/index.html');
  const pega = async (ms = 60) => { await p.waitForTimeout(ms); return p.evaluate(() => window.enviadas.splice(0)); };
  const params = l => l.filter(m => m.t === 'p');
  assert.ok((await pega()).some(m => m.t === 'pronto'));

  // carregar um projeto: aparece na tela e não volta como alteração
  await p.evaluate(() => recebe({ t: 'carrega', p: { vcfFreq: 77, volume: 6.300000190734863, hold: 1, chorus: 2, assign: 2 }, estado: JSON.stringify({ mem: { g: 1, b: 2, n: 3 }, canal: 3, oitava: 48 }), memorias: '' }));
  assert.deepEqual(await pega(), []);
  const val = nome => p.locator(`[role=slider][aria-label="${nome}"]`).getAttribute('aria-valuenow');
  assert.equal(await val('VCF FREQ'), '77'); assert.equal(await val('VOLUME'), '6.3');
  assert.equal(await p.locator('#hold').getAttribute('aria-pressed'), 'true'); assert.equal(await p.locator('.passo, [id^=seq-]').count(), 0);
  // automação vinda do Live
  await p.evaluate(() => recebe({ t: 'params', p: { vcfFreq: 12 } })); assert.equal(await val('VCF FREQ'), '12'); assert.deepEqual(params(await pega()), []);

  // arrastar um slider: vários valores e um só fim de gesto, no final
  const cx = await p.locator('[aria-label="VCF FREQ"]').boundingBox(); const x = cx.x + cx.width / 2, y = cx.y + cx.height / 2;
  await p.mouse.move(x, y); await p.mouse.down(); await p.mouse.move(x, y - 10); await p.mouse.move(x, y - 20); await p.waitForTimeout(50); await p.mouse.up();
  let l = await pega(); assert.ok(params(l).length >= 2 && params(l).every(m => m.k === 'vcfFreq')); assert.equal(l.filter(m => m.t === 'fim').length, 1); assert.ok(l.findIndex(m => m.t === 'fim') > l.findLastIndex(m => m.t === 'p'));
  // teclado da tela, inclusive com Hold ligado (quem segura é o plugin)
  const k = await p.locator('.tecl .br').nth(10).boundingBox(); await p.mouse.move(k.x + 5, k.y + k.height - 10); await p.mouse.down(); await p.mouse.up();
  l = await pega(); assert.equal(l.filter(m => m.t === 'on').length, 1); assert.equal(l.filter(m => m.t === 'off').length, 1); assert.equal(l.find(m => m.t === 'on').n, l.find(m => m.t === 'off').n);
  // escolher uma memória manda todos os controles
  await p.getByTitle('PATCH NUMBER 5').click(); l = await pega(); assert.equal(new Set(params(l).map(m => m.k)).size, 24); assert.ok(l.some(m => m.t === 'fim')); assert.ok(l.some(m => m.t === 'estado'));
  // Hold e modo de vozes
  await p.locator('#hold').click(); await p.getByText('POLY 2').click(); l = params(await pega());
  assert.deepEqual(l.filter(m => ['hold', 'assign'].includes(m.k)).map(m => [m.k, m.v]), [['hold', 0], ['assign', 1]]);
  // o teclado do computador não toca
  await p.keyboard.press('a'); await p.keyboard.press('Space'); assert.deepEqual((await pega()).filter(m => m.t === 'on'), []);
  // gravar numa memória, SAVE e LOAD
  await p.getByTitle(/^WRITE/).click(); await p.getByTitle('PATCH NUMBER 1').click(); l = await pega(); const mem = l.find(m => m.t === 'memorias'); assert.equal(JSON.parse(mem.d).length, 128);
  await p.getByTitle(/^SAVE/).click(); l = await pega(); const arq = l.find(m => m.t === 'salvaArquivo'); assert.ok(arq);
  await p.getByTitle(/^LOAD/).click(); assert.ok((await pega()).some(m => m.t === 'abreArquivo')); 
  const outro = JSON.parse(arq.d); assert.notDeepEqual(outro.patches[9], outro.patches[0]); outro.patches[9] = outro.patches[0];   // um arquivo diferente do que já está no projeto: o igual não é salvo de novo
  await p.evaluate(d => recebe({ t: 'arquivo', d }), JSON.stringify(outro)); l = await pega(); assert.equal(new Set(params(l).map(m => m.k)).size, 24); assert.deepEqual(JSON.parse(l.find(m => m.t === 'memorias').d), outro.patches);
  // Zerar volta também os controles fora da memória
  await p.locator('#zerar').click(); await p.locator('#zerar').click(); l = params(await pega()); for (const n of ['volume', 'transpose', 'hold', 'assign', 'vcfFreq']) assert.ok(l.some(m => m.k === n), n);
  // teclas acesas, vindas do plugin
  await p.evaluate(() => recebe({ t: 'tique', liga: [60] })); assert.ok(await p.locator('[data-n="60"].on').count());
  assert.equal(await p.locator('#zerar').textContent(), 'Zerar'); assert.equal(await p.locator('#fabrica').textContent(), 'Restaurar mem\u00f3rias de f\u00e1brica');
  if (process.argv[3]) await p.screenshot({ path: process.argv[3] });
  assert.deepEqual(erros, []); await nav.close(); console.log('painel: tudo certo');
})().catch(e => { console.error(e); process.exit(1); });
