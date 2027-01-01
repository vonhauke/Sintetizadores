// Compara o motor em C++ com o da página. Uso: node paridade.mjs <caminho do render>
import { carregaMotor } from '../../../tests/medicao/jupiter8/motor.mjs';
import { compara, sorteio } from '../../comum/testes/paridade.mjs';
const Motor = carregaMotor(), { PATCH0, GLOBAL0 } = Motor.dados, cenarios = [], on = n => ['on', n, 0], off = n => ['off', n], r = n => ['r', n];
const toca = [on(48), r(60), on(55), on(64), r(60), off(48), r(40), off(55), off(64), r(100)];
const sp = (p, s) => Object.entries(p).map(([k, v]) => ['sp', s, k, v]), G = g => Object.entries(g).map(([k, v]) => ['g', k, v]);
const poe = (nome, p = {}, g = {}, ev = toca, l = p, fs = 48000) => cenarios.push([nome, fs, [...sp(p, 0), ...sp(l, 1), ...G(g), ...ev]]);
const OPC = { lfoWave: 3, fmDest: 2, pwmSrc: 2, v1Range: 3, v1Wave: 3, sync: 1, v2Low: 1, v2Wave: 3, slope: 1, envSrc: 1, vcaLfo: 3, k1: 1, pol1: 1, k2: 1, vco1Bend: 1, vco2Bend: 1, vcfBend: 1, vcoMod: 1, vcfMod: 1, portMode: 2, assign: 3 };
// tudo atuando um pouco, para cada controle aparecer no som
const BASE = { lfoRate: 6, fmLfo: 1, fmEnv: 1, pwm: 5, pwmSrc: 0, v1Wave: 2, v2Wave: 1, v2Fine: 0.1, cut: 5, res: 4, envMod: 3, vcfLfo: 2, d1: 4, s1: 4, k1: 1, a2: 1, bendVco: 4, bendVcf: 5, vcfBend: 1, lfoVco: 3, lfoVcf: 3, vcfMod: 1, port: 2, portMode: 2, vcaLfo: 1 }, GB = { bend: 0.4, lfoBtn: 1 };
poe('painel inicial'); for (const fs of [44100, 88200, 96000]) poe('painel inicial a ' + fs, {}, {}, toca, {}, fs);
for (const k in PATCH0) { const vs = OPC[k] ? Array.from({ length: OPC[k] + 1 }, (_, i) => i) : k === 'v2Range' ? [0, 7, 36] : k === 'v2Fine' ? [-1, 1] : [0, 10]; for (const v of vs) poe(`${k} = ${v}`, { ...BASE, [k]: v }, GB); }
for (const [k, v] of [['volume', 10], ['volume', 2], ['tune', -1], ['tune', 1], ['bend', -1], ['bend', 1], ['balance', 2], ['balance', 9]]) for (const keyMode of [0, 2]) poe(`${k} ${v} modo ${keyMode}`, BASE, { ...GB, keyMode, [k]: v });
// modos de teclado e de alocação, com mais notas que vozes
const muitas = [...Array.from({ length: 10 }, (_, i) => [on(45 + i * 3), r(10)]).flat(), ...Array.from({ length: 10 }, (_, i) => [off(45 + ((i * 7) % 10) * 3), r(6)]).flat(), on(50), r(40), off(50), r(60)];
const outro = { v1Wave: 1, v2Range: 19, cut: 8, a2: 0, port: 3, portMode: 0 };
for (const keyMode of [0, 1, 2]) for (const assign of [0, 1, 2, 3]) for (const hold of [{}, { holdL: 1 }, { holdU: 1 }]) poe(`modo ${keyMode} alocação ${assign} ${JSON.stringify(hold)}`, { ...BASE, assign }, { keyMode, ...hold }, [...muitas, ...G({ holdL: 0, holdU: 0 }), r(60)], { ...outro, assign: (assign + (keyMode === 1)) % 4 });
poe('troca de modo com nota presa', BASE, {}, [on(50), on(70), r(40), ['g', 'keyMode', 1], r(30), on(52), r(30), ['g', 'keyMode', 2], r(50)], outro);
for (const arpMode of [1, 2, 3, 4]) for (const arpRange of [1, 2, 4]) for (const keyMode of [0, 1]) poe(`arpejo ${arpMode} ${arpRange} modo ${keyMode}`, { ...outro, assign: 1 }, { arpMode, arpRange, arpRate: 9, keyMode }, [on(48), on(55), on(52), on(72), r(300), off(55), r(100), off(48), off(52), off(72), r(60), ['g', 'arpMode', 0], on(50), r(40)]);
poe('arpejo de uma nota', outro, { arpMode: 3, arpRange: 1, arpRate: 10 }, [on(48), r(200), ['g', 'arpMode', 0], r(50)]);
poe('TUNE e pânico', BASE, GB, [['tune'], on(50), on(57), r(60), ['panico'], r(10), on(52), r(60)]);
const rnd = sorteio(7), um = () => { const p = {}; for (const k in PATCH0) p[k] = OPC[k] ? rnd(OPC[k] + 1) | 0 : k === 'v2Range' ? rnd(37) | 0 : k === 'v2Fine' ? +(rnd(2) - 1).toFixed(3) : +(/^a[12]$/.test(k) ? rnd(5) : /^cut$|^level$/.test(k) ? 4 + rnd(6) : /^cross$/.test(k) ? Math.max(0, rnd(14) - 7) : /^lfoDelay$/.test(k) ? rnd(1) : rnd(10)).toFixed(3); return p; };
for (let q = 0; q < 70; q++) poe('mistura ' + q, um(), { keyMode: q % 3, split: 54, balance: +rnd(10).toFixed(2), tune: +(rnd(2) - 1).toFixed(2), bend: +(rnd(2) - 1).toFixed(2), lfoBtn: q & 1 }, toca, um());
// na página, ligar o arpejador também muda RANGE e ASSIGN; no plugin quem faz isso é o painel
await compara({ Motor, exe: process.argv[2], cenarios, mudosOk: 6, perturba: m => { for (const v of m.vozes) v.det += 1e-12; }, msg: (c, a, m) => {
  if (c === 'sp') return { t: 'sp', s: a[0], k: a[1], v: a[2] };
  if (c === 'g') { if (a[0] === 'arpMode' && a[1]) { m.G.arpMode = a[1]; return { t: 'nada' }; } return { t: 'g', k: a[0], v: a[1] }; }
  return { t: c, n: a[0] };
} });
