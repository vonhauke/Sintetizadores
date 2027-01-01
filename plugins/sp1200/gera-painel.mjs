// Gera a página do plugin a partir de sp1200/index.html, sem alterar a original, e o kit de exemplo (kit.json) que o plugin toca sem a janela.
// Uso: node gera-painel.mjs <pasta de saída>
import { writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { abre, escreve } from '../comum/painel.mjs';
import { carregaMotor } from '../../tests/medicao/sp1200/motor.mjs';
const LARGURA = 1200, ALTURA = 1058;                       // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha, trecho } = abre('sp1200/index.html', { sequenciador: true });
moldura('Clone do SP-1200', 'Monza 1200', LARGURA, ALTURA, `.acessorios .barra{margin-bottom:6px!important}
.acessorios .estado{margin:0}
.barra[hidden]{display:none!important}
`);
const exemplo = trecho('function segExemplo() {', 'const estado0 = () =>');
bloco('  <footer>', '</div>\n<input type="file" id="arq-audio"', '');
bloco('    <p style="margin:12px 0 0">Teclado do computador', '  </section>', '');
bloco('<input type="file" id="arq-audio"', '<!-- Motor de som', '');
troca('      <button type="button" class="bp" id="midi">Ativar MIDI</button>\n', '');

// os controles são parâmetros; segmentos, songs, nomes e cortes vão no estado, e as amostras nas memórias
bloco('let tSalva = 0;\nfunction salva()', 'const diz = t =>', `let tSalva = 0, tSons = 0;
const PAR = ['nivel', 'val', 'modo', 'canal'], FORA = ['bpm', 'mixVol', 'metVol', 'ac', 'metro', 'aloc', 'solo', 'cru', 'dyn'];
const textoEstado = () => { const o = Object.assign({}, st, { ordem: st.songMode ? expande(st.songs[st.nSong] || []) : [st.seg], sons: st.sons.map(s => ({ nome: s.nome, centro: s.centro, ini: s.ini, fim: s.fim, n: s.n })) }); for (const k of FORA) delete o[k]; return JSON.stringify(o); };
function salva() { clearTimeout(tSalva); tSalva = setTimeout(() => PONTE.armazem.setItem(CHAVE + ':estado', textoEstado()), 0); }
function salvaSons() { clearTimeout(tSons); tSons = setTimeout(() => PONTE.armazem.setItem(CHAVE + ':patches', JSON.stringify({ sons: audio.map((d, i) => d && { i, d: b64(d) }).filter(Boolean) })), 0); }
`);
bloco('let temEstado = false;', 'let tSalva = 0', '');
bloco('/* áudio dos sons no IndexedDB */', '/* ---------- transporte ---------- */', `const dbPoe = () => salvaSons();
const manda = m => { if (m.t === 'toca' || m.t === 'rep' || m.t === 'apg' || m.t === 'rec') PONTE.manda(m); };   // o resto o plugin já sabe pelos parâmetros e pelo estado
const mandaG = () => PONTE.difere({ mixVol: st.mixVol, metVol: st.metVol, ac: st.ac, metro: st.metro, aloc: +st.aloc, solo: st.solo + 1, cru: +st.cru, dyn: +st.dyn });
const mandaSp = i => { PONTE.difere(Object.fromEntries(PAR.map(k => ['s' + (i + 1) + k, st.sons[i][k]]))); salva(); };
const mandaSom = mandaSp, mandaSeg = () => salva();
const ligaAudio = () => {}, ctx = true;

`);
// transporte: o Live manda. Run/Stop liga o sequenciador, que toca junto com o Play do Live.
bloco('let rodando = false, gravando = false', 'function expande(lista)', `let rodando = false, gravando = false, armado = false, segRod = null, posTick = 0, fila = null, iFila = 0;
function poeRec() { gravando = armado && rodando; PONTE.emite({ t: 'rec', on: +armado }); }
function doLive(m) {                   // o que chega 30 vezes por segundo
  if ('bpm' in m) st.bpm = Math.round(m.bpm * 10) / 10;
  if ('toca' in m && rodando !== !!m.toca) {
    rodando = !!m.toca; posTick = 0; segRod = null; fila = rodando && st.songMode ? expande(st.songs[st.nSong] || []) : null; iFila = 0;
    if (rodando && cx && !cx.livre) poe(null);
    gravando = armado && rodando; pinta();
  }
  if ('pulso' in m) posTick = m.pulso;
  if ('parte' in m && fila) { const unicos = [...new Set(fila)], n = unicos[m.parte]; segRod = st.segs[n] || seg0(); iFila = Math.max(0, fila.indexOf(n)); }
  for (const [apagou, t, i, vel, tune] of m.gravou || []) {
    const g = seg(), j = g.evs.findIndex(e => e[0] === t && e[1] === i && e[3] === tune);
    if (j >= 0) g.evs.splice(j, 1);
    if (!apagou) { if (contaNotas() >= DD.MAX_NOTAS) pisca('Memoria cheia', DD.MAX_NOTAS + ' notas'); else g.evs.push([t, i, vel, tune]); }
  }
  if (m.gravou) salva();
  tela();
}
`);
bloco('function roda() {', '/* ---------- mostrador e contextos', `function roda() {
  st.run = !st.run; PONTE.param('run', +st.run); pinta();
  if (st.run && !rodando) pisca('Run', 'com Play do Live'); else if (!st.run) pisca('Stop', 'nao segue o Live');
}
function gravar() {
  if (st.songMode) { if (rodando) return pisca('Pare primeiro', ''); poe(cx && cx.song ? null : cxSong()); return; }
  armado = !armado; poeRec(); pinta();
}

`);
troca("LEDS.run.classList.toggle('on', rodando);", "LEDS.run.classList.toggle('on', st.run);");
troca('songMode: false, bpm: 94,', 'songMode: false, run: true, bpm: 120,'); troca('voz: 0, dyn: false, aloc', 'voz: 0, dyn: true, aloc');
bloco('function cxTempo() {', 'function cxStep() {', "function cxTempo() { return { livre: true, tela: () => ['Tempo ' + st.bpm.toFixed(1), 'vem do Live'], enter: () => poe(null) }; }\n");
troca("if (dt > 250 && dt < 1500) { st.bpm = limita(Math.round(600000 / dt) / 10, 40, 240); mandaG(); salva(); pisca('Tap tempo', st.bpm.toFixed(1) + ' bpm'); }", "if (dt > 250 && dt < 1500) pisca('Tempo ' + st.bpm.toFixed(1), 'vem do Live');");
troca("() => { st.dyn = true; salva(); }, () => { st.dyn = false; salva(); }", "() => { st.dyn = true; mandaG(); }, () => { st.dyn = false; mandaG(); }");
troca("dbPoe(i, null); manda({ t: 'som', i, d: null }); if (!calado)", 'dbPoe(i, null); mandaSp(i); if (!calado)'); troca("dbPoe(i, null); manda({ t: 'som', i, d: null }); }", 'dbPoe(i, null); mandaSp(i); }');
// arquivos: as janelas de abrir e salvar são as do plugin; arrastar um arquivo para um pad continua na página
troca('  ligaAudio(); if (!ctx) return;\n  try {\n    const ab = await', '  try {\n    const ctx = new OfflineAudioContext(1, 1, 44100), ab = await');
troca("precisa = Math.floor(o.x.length * DD.FA / o.fs);", "precisa = Math.floor((o.total || o.x.length) * DD.FA / o.fs);");
troca("querJson = n; $('arq-json').click(); }", "querJson = n; PONTE.emite({ t: 'abreArquivo' }); }");
troca("pisca('Voz ' + nomeSom(st.voz), 'escolha arquivo'); $('arq-audio').click(); }", "pisca('Voz ' + nomeSom(st.voz), 'escolha arquivo'); PONTE.emite({ t: 'abreAudio' }); }");
bloco("$('carrega').addEventListener", "$('kit').addEventListener", "$('carrega').addEventListener('click', () => PONTE.emite({ t: 'abreAudio' }));\n");
bloco("  const a = el('a'); a.href = URL", "pisca(q === 'seq' ? 'Save Sequences'", "  PONTE.emite({ t: 'salvaArquivo', nome: q === 'seq' ? 'sequencias.json' : 'sons.json', d: JSON.stringify(o) }); ");
troca("'Save Sequences' : 'Save Sounds', 'arquivo salvo'", "'Save Sequences' : 'Save Sounds', 'escolha o lugar'");
// teclado do computador e MIDI da página: fora, para não disputar com o Live
bloco('/* ---------- teclado do computador e MIDI ---------- */', '/* ---------- acessórios ---------- */', "window.addEventListener('blur', () => { for (let k = 0; k < 8; k++) soltaPad(k); tapSeg = false; apagaSeg = false; for (const q in preso) solta(q); });\n\n");
troca("b.focus(); try { b.setPointerCapture", "try { b.setPointerCapture");
troca("if (rodando) roda(); for (let i = 0; i < 32; i++) tiraSom(i, true); st = estado0(); armado = false;", "for (let i = 0; i < 32; i++) tiraSom(i, true); st = Object.assign(estado0(), { bpm: st.bpm }); armado = false; poeRec(); PONTE.param('run', 1);");
bloco('pinta(); pintaBarra();\n(async () => {', '})();\n</script>', `const deKit = () => { DD.kitSintetico().forEach((k, i) => { const d = DD.converte(k.x, k.fs); audio[i] = d; Object.assign(st.sons[i], { nome: k.nome, n: d.length, ini: 0, fim: d.length, centro: limita(k.val, 8, 24) }); }); };
function recebeParams(o) {
  for (const k in o) {
    const m = /^s(\\d+)(nivel|val|modo|canal)$/.exec(k); if (m) { st.sons[m[1] - 1][m[2]] = Math.round(o[k]); continue; }
    if (k === 'mixVol' || k === 'metVol') st[k] = Math.round(o[k] * 10) / 10; else if (k === 'solo') { st.solo = Math.round(o[k]) - 1; $('solo').value = String(st.solo); }
    else if (k === 'aloc' || k === 'dyn' || k === 'run') st[k] = o[k] > 0.5; else if (k === 'cru') { st.cru = Math.round(o[k]); $('cru').checked = !!st.cru; } else if (k === 'ac' || k === 'metro') st[k] = Math.round(o[k]);
  }
}
PONTE.escala(${LARGURA}, ${ALTURA}); pinta();
PONTE.liga(m => {
  if (m.t === 'params') { recebeParams(m.p); pinta(); }
  else if (m.t === 'carrega') {        // janela aberta ou projeto carregado
    const bpm = st.bpm; cx = null; modLed = null; armado = gravando = rodando = false; audio.fill(null); for (const i in orig) delete orig[i];
    let s = null; try { s = saneia(JSON.parse(m.estado || 'null')); } catch (e) {} st = s || estado0(); st.bpm = bpm;
    try { const a = JSON.parse(m.memorias || 'null'); if (a && Array.isArray(a.sons)) { for (const x of a.sons) audio[x.i] = deB64(x.d); } else { const sons = st.sons; deKit(); if (s) sons.forEach((x, i) => { if (x.n !== (audio[i] ? audio[i].length : 0)) x.n = audio[i] ? audio[i].length : 0; }); } } catch (e) { deKit(); }
    st.sons.forEach((x, i) => { const n = audio[i] ? audio[i].length : 0; if (x.n !== n) { x.n = n; x.ini = 0; x.fim = n; } });
    recebeParams(m.p); pinta(); clearTimeout(tSalva); clearTimeout(tSons); setTimeout(() => { PONTE.emite({ t: 'pronto2' }); PONTE.emite({ t: 'rec', on: 0 }); }, 0);
  }
  else if (m.t === 'audio') {
    if (!m.d) return diz('Não consegui ler "' + m.nome + '" como áudio.');
    const b = atob(m.d), u = new Uint8Array(b.length); for (let k = 0; k < u.length; k++) u[k] = b.charCodeAt(k);
    orig[st.voz] = { x: new Float32Array(u.buffer), fs: m.fs, total: m.total, nome: m.nome.replace(/\\.[^.]+$/, '') }; const i = st.voz; setTimeout(() => converteEPoe(i, false), 0);
  }
  else if (m.t === 'arquivo') setTimeout(() => importaJson({ text: async () => m.d }), 0);
  else if (m.t === 'tique') {
    for (const [l, on] of [[m.liga, 1], [m.desliga, 0]]) for (const n of l || []) { const i = n - 36; if (!emMulti() && i >> 3 === st.banco) PADS[i & 7].classList.toggle('toca', !!on); }
    if ('toca' in m || 'bpm' in m || 'pulso' in m || 'parte' in m || m.gravou) { const grav = m.gravou; doLive(grav ? Object.assign({}, m, { gravou: null }) : m); if (grav) setTimeout(() => doLive({ gravou: grav }), 0); }
  }
});
`);
troca('</style>\n<script src="ponte.js">', '.pad.toca{filter:brightness(1.25)}\n</style>\n<script src="ponte.js">');
escreve(fecha(), process.argv[2]);

const D = carregaMotor().dados, seg0 = () => ({ comp: 2, num: 4, den: 4, swing: 0, evs: [] }), b64 = d => Buffer.from(d.buffer, d.byteOffset, d.byteLength).toString('base64');
const segExemplo = new Function('seg0', exemplo + '\nreturn segExemplo();');
writeFileSync(join(process.argv[2], 'kit.json'), JSON.stringify({ sons: D.kitSintetico().map((k, i) => ({ i, val: k.val, modo: k.modo, canal: k.canal, d: b64(D.converte(k.x, k.fs)) })), estado: { songMode: false, seg: 0, ordem: [0], segs: { 0: segExemplo(seg0) } } }));
