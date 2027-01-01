// Uso: node painel.cjs <pasta do painel gerado> [captura.png]   (precisa do Playwright)
const { roda, assert } = require('../../comum/testes/painel.cjs'), fs = require('node:fs'), path = require('node:path');
roda('Monza 1200', 1200, 1058, async t => {
  const { p, pega, recebe, params, estado } = t, lcd = () => p.locator('#lcd').innerText(), bt = n => p.locator(`button[aria-label="${n}"]`).click(), kv = l => params(l).map(m => [m.k, m.v]), dig = async s => { for (const d of s) await p.locator(`button[aria-label^="Tecla ${d}"]`).click(); };
  const kit = JSON.parse(fs.readFileSync(path.join(process.argv[2], 'kit.json'))), base = { mixVol: 8, metVol: 5, ac: 4, metro: 1, aloc: 0, solo: 0, cru: 0, dyn: 1, run: 1 };
  for (let i = 0; i < 32; i++) for (const [k, v] of Object.entries({ nivel: 24, val: 16, modo: 0, canal: i % 8 })) base[`s${i + 1}${k}`] = i < 9 && k !== 'nivel' ? kit.sons[i][k] : v;
  await recebe({ t: 'carrega', p: base, estado: '', memorias: '' }); let l = await pega(); assert.ok(l.every(m => m.t === 'pronto2' || m.t === 'rec'), JSON.stringify(l).slice(0, 300)); assert.match(await p.locator('#pads').innerText(), /Bumbo/);
  await recebe({ t: 'tique', bpm: 97.5, toca: 0 }); assert.match(await lcd(), /Seg 00\s+97\.5bpm/);
  // slider, automação e valor do kit
  await t.arrasta('#faders .fader', 's1nivel', 0, 30); await bt('Modo dos sliders'); await pega(); await recebe({ t: 'params', p: { s2val: 20 } }); assert.equal(await p.locator('#faders .fader').nth(1).getAttribute('aria-valuenow'), '20'); assert.deepEqual(params(await pega()), []);
  // pad: toca com velocidade; o foco não fica no pad
  const pad = async (k, y = 0.9) => { const b = await p.locator('.pad').nth(k).boundingBox(); await p.mouse.move(b.x + b.width / 2, b.y + b.height * y); await p.mouse.down(); await p.mouse.up(); };
  await pad(1); l = await pega(); assert.deepEqual(l.filter(m => m.t === 'toca').map(m => [m.i, m.rec]), [[1, true]]); await p.keyboard.press(' '); await p.keyboard.press('a'); assert.deepEqual((await pega()).filter(m => m.t === 'toca'), []);
  await recebe({ t: 'tique', liga: [37] }); assert.ok(await p.locator('.pad').nth(1).evaluate(e => e.classList.contains('toca'))); await recebe({ t: 'tique', desliga: [37] });
  // gravar com o Live tocando
  await bt('Record/Edit'); assert.ok((await pega()).some(m => m.t === 'rec' && m.on === 1)); await p.waitForTimeout(1700); await recebe({ t: 'tique', toca: 1, pulso: 0, parte: 0 }); assert.match(await lcd(), /Grav C01 T1/); await recebe({ t: 'tique', pulso: 120 }); assert.match(await lcd(), /C02 T2/);
  await recebe({ t: 'tique', gravou: [[0, 30, 6, 25, -1]] }); let e = estado(await pega()); assert.ok(e.segs[0].evs.some(x => x.join() === '30,6,25,-1')); await recebe({ t: 'tique', gravou: [[1, 30, 6, 0, -1]] }); e = estado(await pega()); assert.ok(!e.segs[0].evs.some(x => x.join() === '30,6,25,-1'));
  await dig('1'); assert.match(await lcd(), /Pare primeiro/); await bt('Record/Edit'); await recebe({ t: 'tique', toca: 0 });
  await bt('Run/Stop'); assert.ok(kv(await pega()).some(x => x.join() === 'run,0')); await bt('Run/Stop');
  // outro segmento, programação passo a passo e volta do projeto salvo
  await p.waitForTimeout(1700); await dig('07'); await bt('Mix Change / Step Program'); await pad(0); l = await pega(); e = estado(l); assert.deepEqual([e.seg, e.ordem, e.segs[7].evs.length], [7, [7], 1]);
  await recebe({ t: 'carrega', p: base, estado: JSON.stringify(e), memorias: '' }); assert.match(await lcd(), /Seg 07/); await bt('Mix Change / Step Program'); assert.match(await lcd(), /A1/); await bt('Mix Change / Step Program');
  // song: a lista expandida vai para o plugin
  await bt('Song / Segment'); await bt('Record/Edit'); await dig('0700'); e = estado(await pega()); assert.ok(e.songMode); assert.deepEqual(e.ordem, [7, 0]); await bt('Record/Edit'); await recebe({ t: 'tique', toca: 1, pulso: 0, parte: 1 }); assert.match(await lcd(), /Toca S00/); await recebe({ t: 'tique', toca: 0 }); await bt('Song / Segment');
  // áudio do usuário: no pad escolhido, em 12 bits; e por arrastar
  const onda = new Float32Array(4800).map((_, i) => Math.sin(i / 20)); await bt('Banco de sons'); await pad(5); await p.locator('#carrega').click(); assert.ok((await pega()).some(m => m.t === 'abreAudio')); await recebe({ t: 'audio', nome: 'teste.wav', fs: 48000, total: 4800, d: Buffer.from(onda.buffer).toString('base64') }); l = await pega(200);
  const som = JSON.parse(l.findLast(m => m.t === 'memorias').d).sons; assert.equal(som.length, 10); const meu = som.find(x => x.i === 13), d16 = new Int16Array(Uint8Array.from(Buffer.from(meu.d, 'base64')).buffer); assert.ok(Math.abs(d16.length - 2604) < 3 && Math.max(...d16) > 1900); assert.equal(estado(l).sons[13].nome, 'teste');
  await recebe({ t: 'audio', nome: 'x.txt' }); assert.match(await p.locator('#estado').innerText(), /Não consegui/);
  const wav = Buffer.alloc(44 + 9600); wav.write('RIFF', 0); wav.writeUInt32LE(36 + 9600, 4); wav.write('WAVEfmt ', 8); wav.writeUInt32LE(16, 16); wav.writeUInt16LE(1, 20); wav.writeUInt16LE(1, 22); wav.writeUInt32LE(48000, 24); wav.writeUInt32LE(96000, 28); wav.writeUInt16LE(2, 32); wav.writeUInt16LE(16, 34); wav.write('data', 36); wav.writeUInt32LE(9600, 40); for (let i = 0; i < 4800; i++) wav.writeInt16LE(Math.round(12000 * Math.sin(i / 20)), 44 + 2 * i);
  await p.evaluate(b => { const f = new File([Uint8Array.from(atob(b), c => c.charCodeAt(0))], 'solto.wav'), dt = new DataTransfer(); dt.items.add(f); document.querySelectorAll('.pad')[6].dispatchEvent(new DragEvent('drop', { bubbles: true, dataTransfer: dt })); }, wav.toString('base64')); l = await pega(400); assert.equal(estado(l).sons[14].nome, 'solto');
  // salvar e abrir sequências
  await bt('Disk'); await dig('1'); const arq = (await pega()).find(m => m.t === 'salvaArquivo'); assert.equal(JSON.parse(arq.d).tipo, 'sp1200-seq'); await bt('Disk'); await dig('3'); assert.ok((await pega()).some(m => m.t === 'abreArquivo')); await recebe({ t: 'arquivo', d: arq.d }); assert.match(await lcd(), /Load Sequences/);
  await p.locator('#aleat').click(); await p.locator('#zerar').click(); await p.locator('#zerar').click(); l = await pega(200); e = estado(l); assert.deepEqual([e.seg, e.ordem], [0, [0]]); assert.equal(JSON.parse(l.findLast(m => m.t === 'memorias').d).sons.length, 9);
  await p.locator('#cru').check(); assert.deepEqual(kv(await pega()), [['cru', 1]]); await p.locator('#cru').uncheck();
});
