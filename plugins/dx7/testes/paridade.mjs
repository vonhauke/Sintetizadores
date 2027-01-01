// Compara o motor em C++ com o da página. Uso: node paridade.mjs <caminho do render>
import { carregaMotor } from '../../../tests/medicao/dx7/motor.mjs';
import { compara, sorteio } from '../../comum/testes/paridade.mjs';
import { plano } from '../plano.mjs';
const Motor = carregaMotor(), { FAB, patchInit, norm } = Motor.dados, vozes = [], cenarios = [];
const V = p => { vozes.push(norm(p)); return ['patch', vozes.length - 1]; }, com = (m, b = FAB[1]) => { const p = JSON.parse(JSON.stringify(b)); m(p); return p; };
const acorde = [['on', 48, 100], ['r', 60], ['on', 55, 40], ['on', 76, 127], ['r', 60], ['off', 48], ['r', 60], ['off', 55], ['off', 76], ['r', 120]];
const poe = (nome, p, g = {}, ev = acorde, fs = 48000) => cenarios.push([nome, fs, [V(p), ...Object.entries(g).map(([k, v]) => ['g', k, v]), ...ev]]);
cenarios.push(['voz inicial do motor', 48000, [['inicial'], ...acorde]]);
FAB.forEach((p, i) => { poe(p.nome, p); poe(p.nome + ' outra taxa', p, {}, acorde, [44100, 88200, 96000][i % 3]); }); poe('INIT', patchInit());
const cheio = com(p => p.ops.forEach((o, i) => { o.ol = 70 + i * 4; o.coarse = [1, 2, 1, 3, 1, 5][i]; }));
for (let a = 0; a < 32; a++) poe('algoritmo ' + (a + 1), com(p => { p.alg = a; p.fb = 3 + a % 5; }, cheio));
for (let w = 0; w < 6; w++) for (const [v, d] of [[30, 0], [75, 40], [99, 20]]) poe(`LFO ${w} ${v} ${d}`, com(p => { Object.assign(p, { lfoW: w, lfoV: v, lfoD: d, lfoPmd: 60, lfoAmd: 50, pms: 5, lfoSync: w & 1 }); p.ops[0].ams = 2; p.ops[1].ams = 3; }));
for (const c of [0, 1, 2, 3]) for (const b of [10, 39, 60]) poe(`escala ${c} ${b}`, com(p => p.ops.forEach(o => { o.lc = c; o.rc = (c + 1) % 4; o.ld = 60; o.rd = 90; o.bp = b; o.rs = c * 2; o.kvs = 7; o.ol = Math.max(o.ol, 50); })));
for (const [pr, pl] of [[[20, 30, 40, 50], [99, 20, 50, 50]], [[99, 50, 60, 30], [0, 99, 60, 10]], [[70, 70, 70, 70], [50, 60, 40, 50]]]) poe('pitch EG ' + pl, com(p => { p.pr = pr; p.pl = pl; }));
for (const d of [0, 3, 14]) poe('detune ' + d, com(p => { p.ops[0].det = d; p.ops[1].fine = 50; p.ops[2].coarse = 0; p.ops[3].modo = 1; p.ops[3].coarse = 2; p.ops[3].fine = 33; p.ops[3].ol = 70; }));
poe('sem sync', com(p => { p.sync = 0; })); for (const tr of [0, 48]) poe('transposição ' + tr, com(p => { p.tr = tr; }));
const mono = [['on', 48, 90], ['r', 40], ['on', 55, 90], ['r', 40], ['on', 43, 90], ['r', 40], ['off', 43], ['r', 40], ['off', 48], ['off', 55], ['r', 60], ['on', 60, 90], ['r', 40], ['off', 60], ['r', 30]];
for (const portaModo of [0, 1]) for (const gliss of [0, 1]) for (const portaTime of [0, 40, 80]) poe(`mono ${portaModo} ${gliss} ${portaTime}`, FAB[3], { mono: 1, portaModo, gliss, portaTime }, mono);
poe('pedal com portamento', FAB[3], { portaTime: 50 }, [['sus', 1], ['on', 48, 90], ['r', 30], ['off', 48], ['on', 60, 90], ['r', 40], ['off', 60], ['r', 30], ['sus', 0], ['r', 80]]);
const ctl = [['on', 50, 100], ['r', 30], ['ctl', 'bend', 0.6], ['r', 30], ['ctl', 'bend', -1], ['r', 30], ['ctl', 'bend', 0], ...['wheel', 'foot', 'breath', 'at'].flatMap(k => [['ctl', k, 0.7], ['r', 40], ['ctl', k, 0], ['r', 10]])];
for (const g of [{ bendRange: 12 }, { bendStep: 5 }, { tune: -40 }, { vol: 0.3 }, { 'foot.pitch': 1, 'foot.range': 99 }, { 'breath.amp': 1, 'at.amp': 1 }, { 'at.bias': 1, 'at.range': 99, 'foot.bias': 1 }]) poe('controles ' + JSON.stringify(g), com(p => { p.pms = 6; p.ops[0].ams = 3; p.ops[1].ams = 1; }), g, ctl);
poe('mais notas que vozes', FAB[4], {}, [...Array.from({ length: 20 }, (_, i) => [['on', 40 + i * 2, 90], ['r', 5]]).flat(), ...Array.from({ length: 20 }, (_, i) => ['off', 40 + i * 2]), ['r', 60]]);
poe('pânico', FAB[0], {}, [['on', 50, 99], ['r', 40], ['panico'], ['on', 52, 99], ['r', 60]]);
cenarios.push(['voz trocada com nota presa', 48000, [V(FAB[0]), ['on', 50, 99], ['r', 40], V(FAB[3]), ['r', 60], ['off', 50], ['r', 60]]]);
const rnd = sorteio(9), ri = n => rnd(n) | 0, q4 = f => [0, 1, 2, 3].map(f);
for (let q = 0; q < 70; q++) poe('sorteio ' + q, { ops: [0, 1, 2, 3, 4, 5].map(() => ({ r: q4(() => 25 + ri(75)), l: q4(k => k === 3 ? 0 : 40 + ri(60)), bp: ri(100), ld: ri(60), rd: ri(60), lc: ri(4), rc: ri(4), rs: ri(8), ams: ri(4), kvs: ri(8), ol: 50 + ri(50), modo: ri(8) ? 0 : 1, coarse: ri(8), fine: ri(3) ? 0 : ri(100), det: ri(15) })),
  pr: q4(() => 30 + ri(70)), pl: q4(() => 40 + ri(20)), alg: ri(32), fb: ri(8), sync: ri(2), lfoV: ri(100), lfoD: ri(60), lfoPmd: ri(50), lfoAmd: ri(50), lfoSync: ri(2), lfoW: ri(6), pms: ri(8), tr: 12 + ri(25) }, { tune: ri(150) - 75, mono: ri(4) ? 0 : 1, portaTime: ri(2) * 50 });
// as vozes viajam como números para o C++ e como objeto para o JavaScript
await compara({ Motor, exe: process.argv[2], mudosOk: 2, cenarios, linha: x => x[0] === 'patch' ? ['patch', ...plano(vozes[x[1]])] : x, msg: (c, a) => {
  if (c === 'inicial') return { t: 'patch', p: FAB[0] };
  if (c === 'patch') return { t: c, p: vozes[a[0]] };
  if (c === 'g') { const [k, f] = a[0].split('.'); return f ? { t: 'gs', g: { ctl: { [k]: { [f]: a[1] } } } } : { t: 'g', k, v: a[1] }; }
  return c === 'ctl' ? { t: c, k: a[0], v: a[1] } : c === 'sus' ? { t: c, on: a[0] } : { t: c, n: a[0], v: a[1] };
} });
