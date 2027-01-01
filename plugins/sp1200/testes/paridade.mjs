// Compara o motor em C++ com o da página. Uso: node paridade.mjs <caminho do render>
import { carregaMotor } from '../../../tests/medicao/sp1200/motor.mjs';
import { compara, sorteio } from '../../comum/testes/paridade.mjs';
const Motor = carregaMotor(), D = Motor.dados, cenarios = [], rnd = sorteio(5), ri = n => rnd(n) | 0;
const kit = D.kitSintetico().map(k => ({ d: Array.from(D.converte(k.x, k.fs)), p: [24, k.val, k.modo, k.canal, 0, 0] }));
const som = i => [['som', i, kit[i].d.length, ...kit[i].d], ['sp', i, ...kit[i].p]], todos = kit.flatMap((_, i) => som(i));
const sp = (i, o) => { const p = [...kit[i].p], K = ['nivel', 'val', 'modo', 'canal', 'ini', 'fim']; for (const k in o) p[K.indexOf(k)] = o[k]; return ['sp', i, ...p]; };
const g = (o = {}) => ['g', ...Object.values({ bpm: 120.3, mixVol: 0.8, metVol: 0.5, ac: 6, metro: 24, aloc: 0, solo: -1, cru: 0, ...o })];
kit.forEach((_, i) => { for (const fs of [44100, 48000, 96000]) cenarios.push([`som ${i} a ${fs}`, fs, [...som(i), g(), ['toca', i, 31, -1], ['r', 90], ['toca', i, 12, 20], ['r', 90]]]); });
for (const canal of [0, 2, 4, 7]) for (const [modo, val] of [[0, 5], [0, 28], [1, 0], [1, 20], [1, 31]]) for (const cru of [0, 1]) cenarios.push([`canal ${canal} modo ${modo} ${val} ${cru}`, 48000, [...som(1), sp(1, { canal, modo, val, nivel: 31 }), g({ cru }), ['toca', 1, 31, -1], ['r', 120]]]);
cenarios.push(['cortes', 48000, [...som(0), sp(0, { ini: 700, fim: 3000 }), g(), ['toca', 0, 31, -1], ['r', 90]]]);
cenarios.push(['mesmo canal e canal parceiro', 48000, [...todos, sp(3, { canal: 6 }), g({ aloc: 1 }), ['toca', 3, 31, -1], ['r', 20], ['toca', 2, 31, -1], ['r', 20], ['toca', 7, 31, -1], ['r', 90]]]);
for (let solo = 0; solo < 8; solo++) cenarios.push(['solo ' + solo, 48000, [...todos, g({ solo }), ...kit.map((_, i) => ['toca', i, 31, -1]), ['r', 90]]]);
cenarios.push(['volume no máximo', 48000, [...kit.flatMap((_, i) => [som(i)[0], sp(i, { nivel: 31 })]), g({ mixVol: 1 }), ...kit.map((_, i) => ['toca', i, 31, -1]), ['r', 90]]]);
cenarios.push(['repetição', 48000, [...todos, g(), ['seg', 1, 4, 4, 12, 0], ['run', 48000, 0], ['rep', 2, 25, -1, 1], ['r', 200], ['rep', 2, 25, -1, 0], ['r', 60]]]);
for (let q = 0; q < 24; q++) {
  const fs = [44100, 48000, 96000][q % 3], num = [4, 3, 5][ri(3)], den = [4, 8][ri(2)], comp = 1 + ri(2), total = comp * num * 96 / den, n = 20 + ri(30), evs = [];
  for (let k = 0; k < n; k++) evs.push(ri(total), ri(9), 1 + ri(31), ri(4) ? -1 : ri(32));
  cenarios.push([`sequência ${q}`, fs, [...todos, g({ bpm: 70.1 + ri(110), metro: [0, 24, 12][ri(3)] }), ['seg', comp, num, den, 12 + q % 6, n, ...evs], ['run', fs, q & 1], ['r', fs > 90000 ? 1500 : 800]]]);
}
const KP = ['nivel', 'val', 'modo', 'canal', 'ini', 'fim'], KG = ['bpm', 'mixVol', 'metVol', 'ac', 'metro', 'aloc', 'solo', 'cru'];
await compara({ Motor, exe: process.argv[2], cenarios, mudosOk: 8, msg: (c, a, m) => {
  if (c === 'som') return { t: c, i: a[0], d: Int16Array.from(a.slice(2)) };
  if (c === 'sp') { const p = Object.fromEntries(KP.map((k, i) => [k, a[i + 1]])); p.fim = p.fim || m.sons[a[0]].d.length; return { t: c, i: a[0], p }; }
  if (c === 'toca') return { t: c, i: a[0], vel: a[1], tune: a[2] };
  if (c === 'g') return { t: c, p: Object.fromEntries(KG.map((k, i) => [k, a[i]])) };
  if (c === 'rep') return { t: c, i: a[0], vel: a[1], tune: a[2], on: a[3] };
  if (c === 'run') return { t: c, on: 1, rec: a[1] };
  const [comp, num, den, swing, , ...e] = a, evs = []; for (let i = 0; i < e.length; i += 4) evs.push(e.slice(i, i + 4)); return { t: c, evs, total: comp * num * 96 / den, swing, tpc: num * 96 / den };
} });
