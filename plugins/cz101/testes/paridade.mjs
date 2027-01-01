// Compara o motor em C++ com o da página. Uso: node paridade.mjs <caminho do render>
import { carregaMotor } from '../../../tests/medicao/cz101/motor.mjs';
import { compara, sorteio } from '../../comum/testes/paridade.mjs';
import { plano } from '../plano.mjs';
const Motor = carregaMotor(), { PRESETS, INIT, tom, E } = Motor.dados, tons = [];
const acorde = [['on', 48], ['r', 60], ['on', 55], ['on', 84], ['r', 60], ['off', 48], ['r', 60], ['off', 55], ['off', 84], ['r', 150]], cenarios = [];
const T = (t, c = 'tom') => { tons.push(tom(t)); return [c, '#' + (tons.length - 1)]; };
const poe = (nome, t, g = {}, ev = acorde, fs = 48000) => cenarios.push([nome, fs, [T(t), ...Object.entries(g).map(([k, v]) => ['p', k, v]), ...ev]]);
PRESETS.forEach((t, i) => { poe(t.nome, t); poe(t.nome + ' a 44100', t, {}, acorde, [44100, 88200, 96000][i % 3]); }); poe('INIT', INIT);
const com = (m, b = PRESETS[0]) => { const t = JSON.parse(JSON.stringify(b)); m(t); return t; };
for (let w = 1; w <= 8; w++) for (const v of [0, 1, 4, 7]) poe(`onda ${w}+${v}`, com(t => { t.lines[0].w = [w, v]; }, PRESETS[1]));
for (let k = 0; k <= 9; k += 3) poe('key follow ' + k, com(t => { t.lines[0].kfW = t.lines[0].kfA = k; }));
for (let w = 1; w <= 4; w++) for (const [d, r, p] of [[99, 99, 0], [50, 60, 20], [10, 0, 40]]) poe(`vibrato ${w} ${d} ${r} ${p}`, com(t => { t.vib = { w, d, r, p }; }));
for (const ls of [0, 1, 2, 3]) for (const m of ['', 'ring', 'noise']) poe(`linhas ${ls} ${m}`, com(t => { t.lineSel = ls; t.ring = t.noise = 0; if (m) t[m] = 1; t.det = { s: -1, o: 1, n: 7, f: 33 }; t.oct = ls % 3 - 1; }, PRESETS[4]));
for (const r of [0, 30, 60, 99]) for (const l of [20, 63, 64, 99]) poe(`DCO ${r} ${l}`, com(t => { t.lines[0].dco = E([[r, l], [60, 0], [70, 30], [50, 0]], 2, 3); }));
const mono = [['on', 48], ['r', 50], ['on', 55], ['r', 50], ['on', 43], ['r', 50], ['off', 43], ['r', 50], ['off', 48], ['off', 55], ['r', 100]];
for (const g of [{ solo: 1 }, { solo: 1, portOn: 1, portTime: 40 }, { solo: 1, portOn: 1, portTime: 0 }, { mix: 1, mixLevel: 5 }]) cenarios.push(['mono ' + JSON.stringify(g), 48000, [T(PRESETS[1]), T(PRESETS[4], 'tom2'), ...Object.entries(g).map(x => ['p', ...x]), ...mono]]);
for (const g of [{ bend: 1, bendRange: 12 }, { bend: -0.37 }, { master: -100 }, { transp: 6 }, { vol: 1 }, { vol: 0.2 }, { vibOn: 0 }]) poe(JSON.stringify(g), PRESETS[0], g);
poe('mais notas que vozes', PRESETS[0], {}, [...Array.from({ length: 12 }, (_, i) => [['on', 40 + i * 3], ['r', 12]]).flat(), ...Array.from({ length: 12 }, (_, i) => ['off', 40 + i * 3]), ['r', 120]]);
poe('pedal', PRESETS[0], {}, [['sust', 1], ['on', 50], ['r', 40], ['off', 50], ['r', 60], ['on', 57], ['r', 30], ['sust', 0], ['r', 60], ['off', 57], ['r', 100]]);
poe('pânico', PRESETS[0], {}, [['on', 50], ['r', 40], ['panico'], ['on', 52], ['r', 60]]);
const rnd = sorteio(5), ri = n => rnd(n) | 0, env = tipo => { const f = 1 + ri(7); return E(Array.from({ length: f + 1 }, () => [30 + ri(70), tipo ? ri(100) : ri(40)]), ri(f + 1) - 1, f); };
for (let q = 0; q < 60; q++) poe('sorteio ' + q, { lineSel: ri(4), oct: ri(3) - 1, det: { s: ri(2) ? 1 : -1, o: ri(4), n: ri(12), f: ri(61) }, vib: { w: 1 + ri(4), d: ri(100), r: ri(100), p: ri(50) }, ring: ri(2), noise: ri(2),
  lines: [0, 1].map(() => ({ w: [1 + ri(8), ri(9)], dco: env(0), dcw: env(1), dca: env(1), kfW: ri(10), kfA: ri(10) })) }, { master: ri(200) - 100 });
// os timbres viajam como números para o C++ e como objeto para o JavaScript
await compara({ Motor, exe: process.argv[2], mudosOk: 4, linha: x => x[0].startsWith('tom') ? [x[0], ...plano(tons[+x[1].slice(1)])] : /^o(n)$/.test(x[0]) ? [...x, 0] : x, cenarios,
  msg: (c, a) => c.startsWith('tom') ? { t: c, tom: tons[+a[0].slice(1)] } : c === 'p' ? { t: 'p', k: a[0], v: a[1] } : c === 'sust' ? { t: c, v: a[0] } : { t: c, n: a[0] } });
