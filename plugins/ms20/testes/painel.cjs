// Confere no Chromium a conversa entre o painel gerado e o plugin (aqui simulado).
// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { chromium } = require('playwright'), assert = require('node:assert/strict');
(async () => {
  const nav = await chromium.launch(), p = await nav.newPage({ viewport: { width: 1071, height: 608 } });
  const erros = []; p.on('pageerror', e => erros.push(e.message));
  await p.addInitScript(() => { window.enviadas = []; const o = {}; window.__JUCE__ = { backend: { emitEvent: (n, m) => window.enviadas.push(m), addEventListener: (n, f) => { o[n] = f; } } }; window.recebe = m => o.plugin(m); });
  await p.goto('file://' + require('node:path').resolve(process.argv[2]) + '/index.html');
  const pega = async (ms = 60) => { await p.waitForTimeout(ms); return p.evaluate(() => window.enviadas.splice(0)); };
  const params = l => l.filter(m => m.t === 'p'), cabos = l => JSON.parse(l.findLast(m => m.t === 'estado').d).cabos;
  assert.ok((await pega()).some(m => m.t === 'pronto'));
  // tudo cabe na janela
  const alt = await p.evaluate(() => document.querySelector('.wrap').getBoundingClientRect().bottom - innerHeight); assert.ok(alt <= 1, 'sobra ' + alt);

  // carregar um projeto: aparece na tela e não volta como alteração
  await p.evaluate(() => recebe({ t: 'carrega', p: { lpCut: 7.300000190734863, vco2Wave: 3, roda: -0.25, hold: 1 }, estado: JSON.stringify({ cabos: { total: 'shOut', shClock: 'mgRect', lixo: 'roda' } }), memorias: '' }));
  assert.deepEqual(await pega(), []);
  const val = nome => p.locator(`[role=slider][aria-label="${nome}"]`).getAttribute('aria-valuenow');
  assert.equal(await val('LOWPASS CUTOFF FREQUENCY'), '7.3'); assert.equal(await val('VCO 2 WAVE FORM'), '3'); assert.equal(await p.locator('.roda').getAttribute('aria-valuenow'), '-0.25');
  assert.equal(await p.locator('#hold').getAttribute('aria-pressed'), 'true'); assert.equal(await p.locator('.passo, [id^=seq-]').count(), 0);
  assert.equal(await p.locator('.fios path').count(), 4);   // dois cabos, cada um com a sombra
  // automação vinda do Live e LEDs
  await p.evaluate(() => { recebe({ t: 'params', p: { lpCut: 1.2 } }); recebe({ t: 'tique', luzes: 5, liga: [60] }); });
  assert.equal(await val('LOWPASS CUTOFF FREQUENCY'), '1.2'); assert.deepEqual(await pega(), []);
  assert.equal(await p.locator('.led.on').count(), 3);      // MG, gatilho do processador externo e ON do volume
  assert.ok(await p.locator('[data-n="60"].on').count());

  // girar um knob: vários valores e um só fim de gesto, no final
  const cx = await p.locator('[aria-label="LOWPASS CUTOFF FREQUENCY"]').boundingBox(), x = cx.x + cx.width / 2, y = cx.y + cx.height / 2;
  await p.mouse.move(x, y); await p.mouse.down(); await p.mouse.move(x, y - 20); await p.mouse.move(x, y - 40); await p.waitForTimeout(50); await p.mouse.up();
  let l = await pega(); assert.ok(params(l).length >= 2 && params(l).every(m => m.k === 'lpCut')); assert.equal(l.filter(m => m.t === 'fim').length, 1); assert.ok(l.findIndex(m => m.t === 'fim') > l.findLastIndex(m => m.t === 'p'));
  // ligar e tirar cabos
  await p.locator('[data-j="eg1Rev"]').click(); await p.locator('[data-j="lpCv"]').click(); l = await pega(); assert.deepEqual(cabos(l), { total: 'shOut', shClock: 'mgRect', lpCv: 'eg1Rev' });
  await p.locator('[data-j="total"]').click(); assert.deepEqual(cabos(await pega()), { shClock: 'mgRect', lpCv: 'eg1Rev' });
  if (process.argv[3]) await p.screenshot({ path: process.argv[3] });
  await p.locator('#tira-cabos').click(); assert.deepEqual(cabos(await pega()), {});
  // teclado da tela com Hold ligado (quem segura é o plugin) e botão momentâneo
  const k = await p.locator('.tecl .br').nth(10).boundingBox(); await p.mouse.move(k.x + 5, k.y + k.height - 10); await p.mouse.down(); await p.mouse.up();
  l = await pega(); assert.equal(l.filter(m => m.t === 'on').length, 1); assert.equal(l.filter(m => m.t === 'off').length, 1); assert.equal(l.find(m => m.t === 'on').n, l.find(m => m.t === 'off').n);
  const b = await p.locator('#momento').boundingBox(); await p.mouse.move(b.x + 9, b.y + 9); await p.mouse.down(); await p.mouse.up(); assert.deepEqual(params(await pega()).map(m => [m.k, m.v]), [['botao', 1], ['botao', 0]]);
  // o teclado do computador não toca
  await p.locator('#hold').click(); assert.deepEqual(params(await pega()).map(m => [m.k, m.v]), [['hold', 0]]);
  await p.keyboard.press('a'); await p.keyboard.press('z'); assert.deepEqual((await pega()).filter(m => m.t === 'on'), []);
  // Zerar manda todos os controles e tira os cabos
  await p.locator('[data-j="white"]').click(); await p.locator('[data-j="extSig"]').click(); await pega();
  await p.locator('#zerar').click(); await p.locator('#zerar').click(); l = await pega(); assert.ok(new Set(params(l).map(m => m.k)).size >= 37); assert.deepEqual(cabos(l), {}); assert.equal(params(l).find(m => m.k === 'lpCut').v, 4.5);
  assert.deepEqual(erros, []); await nav.close(); console.log('painel: tudo certo');
})().catch(e => { console.error(e); process.exit(1); });
