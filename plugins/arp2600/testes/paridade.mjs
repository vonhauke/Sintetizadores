// Compara o motor em C++ com o da página. Uso: node paridade.mjs <caminho do render>
import { carregaMotor } from '../../../tests/medicao/arp2600/motor.mjs';
import { compara, sorteio } from '../../comum/testes/paridade.mjs';
const Motor = carregaMotor(), { PADRAO, SAIDAS, NE, BI } = Motor.dados;
const toca = [['on', 48, 0], ['r', 60], ['on', 43, 0], ['r', 60], ['off', 43], ['r', 40], ['off', 48], ['r', 100]], cenarios = [];
const poe = (nome, p = {}, cabos = [], ev = toca, fs = 48000) => cenarios.push([nome, fs, [...Object.entries(p).map(([k, v]) => ['p', k, v]), ...cabos.map(c => ['cabo', ...c]), ...ev]]);
const CHAVE = { lf1: 1, lf2: 1, lf3: 1, rmDC: 1, gateSw: 1 }, FAIXA = { pw2: [10, 90], pw3: [10, 90], pan: [-1, 1], tune: [-1, 1], interval: [0, 2], preRange: [0, 2], fine1: [-1, 1], fine2: [-1, 1], fine3: [-1, 1], ffine: [-1, 1] };
// tudo aberto um pouco, para cada controle aparecer no som
const AUDIVEL = { v1b: 0.1, v1c: 0.1, v1d: 0.05, v2b: 0.1, v2c: 0.1, v2d: 0.05, v3b: 0.05, v3c: 0.1, v3d: 0.05, pwm2: 0.3, rmA: 0.5, rmB: 0.5, fa1: 0.5, fa4: 0.5, fa5: 0.2, fc3: 0.1, va2: 0.3, vexp: 0.5, vlin: 0.5, m1: 0.2, preGain: 0.2, ef: 0.5, vp2: 0.1, vp4: 0.3, vp6: 0.2, lag: 0.3, f2: 0.3 };
poe('painel inicial'); for (const fs of [44100, 96000]) poe('painel inicial a ' + fs, {}, [], toca, fs);
for (const k in PADRAO) for (const v of CHAVE[k] ? [1] : k === 'preRange' ? [1, 2] : [FAIXA[k]?.[0] ?? 0, FAIXA[k]?.[1] ?? 1]) poe(`${k} = ${v}`, { ...AUDIVEL, [k]: v }, k === 'preRange' || k === 'preGain' || k === 'ef' ? [['noise', 'preIn'], ['ef', 'fc2']] : k === 'vp2' || k === 'vp4' ? [['inv1', 'fc2']] : k === 'vp6' ? [['inv2', 'fc2']] : k === 'lag' ? [['clk', 'lagIn'], ['lag', 'fc2']] : []);
// cada saída no controle do filtro e cada entrada com duas fontes
const jacksS = SAIDAS.slice(4).filter(s => s !== 'mult').concat('mult1'), jacksE = Object.keys(NE).map(e => e.replace('_i', ''));
jacksS.forEach(s => poe(`saída ${s} em fc2`, AUDIVEL, [[s, 'fc2'], ...(s === 'mult1' ? [['clk', 'mult2']] : s === 'swC' ? [['v1saw', 'swA'], ['v2sin', 'swB']] : /^sw/.test(s) ? [['v1saw', 'swC']] : [])]));
jacksE.forEach((e, i) => { for (const s of [jacksS[i * 5 % jacksS.length], jacksS[(i * 7 + 3) % jacksS.length]]) if (s !== e) poe(`${s} em ${e}`, AUDIVEL, [[s, e], ...(BI[e] ? [[/^mult/.test(e) ? (e === 'mult4' ? 'mult3' : 'mult4') : e === 'swC' ? 'swA' : 'swC', 'fc2']] : [])]); });
poe('auto-oscilação', { res: 1, ff: 0.5, fa2: 0, fa3: 0 }); poe('MANUAL START', {}, [], [['manual', 1], ['r', 80], ['manual', 0], ['r', 80]]);
poe('portamento e pânico', { porta: 0.6, tune: 0.2 }, [], [['on', 40, 0], ['r', 60], ['off', 40], ['on', 60, 0], ['r', 80], ['panico'], ['r', 80]]);
poe('controles mudando', AUDIVEL, [], [['on', 40, 0], ...Array.from({ length: 50 }, (_, i) => [['p', 'ff', i / 50], ['p', 'res', 1 - i / 50], ['p', 'f2', 0.2 + i / 100], ['p', 'nCor', i / 50], ['r', 6]]).flat()]);
const rnd = sorteio(11);
for (let q = 0; q < 50; q++) {
  const p = {}, c = []; for (const k in PADRAO) { const [a, b] = FAIXA[k] || [0, 1]; p[k] = CHAVE[k] ? rnd(1) > 0.8 ? 1 : 0 : k === 'preRange' ? rnd(3) | 0 : k === 'deriva' ? 1 : /^(atk|arA|porta)$/.test(k) ? +rnd(0.5).toFixed(3) : /^v\d[bcd]$|^fc3$/.test(k) ? +rnd(0.3).toFixed(3) : +(a + rnd(b - a)).toFixed(3); }
  for (let i = rnd(6) | 0; i > 0; i--) { const s = jacksS[rnd(jacksS.length) | 0], e = jacksE[rnd(jacksE.length) | 0]; if (s !== e && !c.some(x => x[1] === e)) c.push([s, e]); }
  poe('mistura ' + q, p, c);
}
const cabos = new WeakMap();
await compara({ Motor, exe: process.argv[2], cenarios, mudosOk: 8, perturba: m => { m.ph[0] += 1e-15; m.ph[1] -= 1e-15; }, msg: (c, a, m) => {
  if (c === 'p') return { t: 'p', k: a[0], v: a[1] };
  if (c === 'cabo') { const l = cabos.get(m) || []; l.push(a); cabos.set(m, l); return { t: 'cabos', c: l }; }
  return c === 'manual' ? { t: c, v: a[0] } : { t: c, n: a[0] };
} });
