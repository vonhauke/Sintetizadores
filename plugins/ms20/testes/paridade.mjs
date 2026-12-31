// Compara o motor em C++ com o da página, cenário a cenário. Uso: node paridade.mjs <caminho do render>
import { readFileSync, mkdtempSync, rmSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { carregaMotor } from '../../../tests/medicao/ms20/motor.mjs';
const LIMITE = -100, exe = process.argv[2], Motor = carregaMotor(), { PADRAO, FONTES, DESTINOS } = Motor.dados;
const ps = o => Object.entries(o).map(([k, v]) => ['p', k, v]);
const toca = [['on', 36], ['r', 60], ['on', 48], ['r', 60], ['off', 48], ['r', 40], ['off', 36], ['r', 100]];
const cen = [], poe = (nome, p = {}, cabos = {}, ev = toca, fs = 48000) => cen.push([nome, fs, [...ps(p), ...Object.entries(cabos).map(([d, s]) => ['cabo', d, s]), ...ev]]);
poe('painel inicial'); for (const fs of [44100, 96000]) poe('painel inicial a ' + fs, {}, {}, toca, fs);
// cada controle nos extremos e num valor quebrado
for (const k in PADRAO) {
  if (k === 'botao') continue;
  const vs = /Wave$|Scale$/.test(k) && k !== 'mgWave' ? [0, 1, 2, 3] : k === 'roda' ? [-1, 1] : /pitch|tune/.test(k) ? [-5, 3.3, 5] : [0, 3.7, 10];
  for (const v of vs) poe(`${k} = ${v}`, { [k]: v });
}
// cada entrada do painel de cabos com três fontes, e os controles que a tornam audível
const AUDIVEL = { fmMg: 3, fmEg1: 3, hpMg: 4, hpEg2: 4, lpMg: 4, lpEg2: 4, eg1Attack: 5, eg1Delay: 2, espThr: 2, mgFreq: 9 };
DESTINOS.forEach((d, i) => { for (let j = 0; j < 3; j++) poe(`cabo ${FONTES[(i * 3 + j * 7) % FONTES.length]} em ${d}`, AUDIVEL, { [d]: FONTES[(i * 3 + j * 7) % FONTES.length], ...(d === 'vcaCtl' ? { vcaIn: 'mgTri', total: 'vcaOut' } : d === 'vcaIn' ? { vcaCtl: 'eg1Rev', total: 'vcaOut' } : d === 'shIn' ? { shClock: 'mgRect', total: 'shOut' } : d === 'shClock' ? { shIn: 'white', total: 'shOut' } : d === 'espIn' ? { lpCv: 'espEnv', eg1Trig: 'espTrig', vco2Cv: 'espCv' } : {}) }); });
for (const s of FONTES) poe(`fonte ${s} no TOTAL`, AUDIVEL, { total: s });
// auto-oscilação: qualquer diferença mínima cresceria aqui
poe('dois filtros em auto-oscilação', { hpPeak: 10, hpCut: 5, lpPeak: 10, lpCut: 6, lpMg: 5 });
poe('só o passa-baixas oscilando', { lvl1: 0, lvl2: 0, lpPeak: 10, lpCut: 6 });
poe('portamento, roda e botão', { porta: 5, fmMg: 2 }, { total: 'roda', eg1Trig: 'botao' }, [['on', 36], ['r', 60], ['off', 36], ['on', 60], ['p', 'roda', 0.7], ['p', 'botao', 1], ['r', 60], ['p', 'botao', 0], ['p', 'roda', -0.3], ['r', 80], ['panico'], ['r', 80]]);
poe('controles mudando com a nota presa', {}, {}, [['on', 40], ...Array.from({ length: 60 }, (_, i) => [['p', 'lpCut', i / 6], ['p', 'lpPeak', 10 - i / 6], ['p', 'vco1Wave', i >> 3 & 3], ['p', 'vco2Wave', i >> 2 & 3], ['r', 6]]).flat()]);
// tudo misturado, sempre com a mesma semente
let sem = 7; const rnd = n => (sem = (Math.imul(sem, 1103515245) + 12345) >>> 0) / 4294967296 * n;
for (let q = 0; q < 40; q++) {
  const p = {}, cabos = {}; for (const k in PADRAO) p[k] = k === 'botao' ? 0 : k === 'volume' ? 7 : /Wave$|Scale$/.test(k) && k !== 'mgWave' ? rnd(4) | 0 : k === 'roda' ? +(rnd(2) - 1).toFixed(2) : /pitch|tune/.test(k) ? +(rnd(10) - 5).toFixed(1) : /Attack|Delay|porta/.test(k) ? +rnd(6).toFixed(1) : +rnd(10).toFixed(1);
  for (let c = rnd(6) | 0; c > 0; c--) cabos[DESTINOS[rnd(DESTINOS.length) | 0]] = FONTES[rnd(FONTES.length) | 0];
  poe('mistura ' + q, p, cabos);
}

const dir = mkdtempSync(join(tmpdir(), 'paridade-')); let falhas = 0, pior = -999, cpu = 0, mudos = 0;
for (const [nome, fs, ev] of cen) {
  const m = new Motor(fs), blocos = [], cabos = {};
  for (const [c, a, b] of ev) {
    if (c === 'r') for (let i = 0; i < a; i++) { const L = new Float32Array(128); m.process(L, L, 128); blocos.push(L); }
    else if (c === 'cabo') { cabos[a] = b; m.msg({ t: 'cabos', c: cabos }); }
    else m.msg(c === 'p' ? { t: 'p', k: a, v: b } : { t: c, n: a });
  }
  const arq = join(dir, 'x.f32'), r = spawnSync(exe, [arq], { input: fs + '\n' + ev.map(e => e.join(' ')).join('\n'), encoding: 'utf8' });
  if (r.status !== 0) throw new Error(`render falhou em "${nome}": ${r.status} ${r.stderr}`);
  const buf = readFileSync(arq), y = new Float32Array(buf.buffer, buf.byteOffset, buf.length / 4); let s = 0, e = 0, i = 0;
  if (y.length !== blocos.length * 128) throw new Error('tamanho diferente em ' + nome);
  for (const B of blocos) for (const x of B) { s += x * x; e += (x - y[i++]) ** 2; }
  if (!(s > 1e-9)) { mudos++; console.log(`mudo  ${nome} (diferença ${Math.sqrt(e)})`); if (!(e < 1e-12)) falhas++; continue; }
  const dB = 10 * Math.log10(e / s + 1e-20); pior = Math.max(pior, dB); cpu = Math.max(cpu, +r.stdout);
  if (!(dB < LIMITE)) { falhas++; console.log(`FORA  ${nome}: ${dB.toFixed(1)} dB`); }
}
rmSync(dir, { recursive: true });
console.log(`${cen.length} cenários (${mudos} mudos nos dois motores), ${falhas} fora do limite de ${LIMITE} dB; pior diferença ${pior.toFixed(1)} dB; CPU no pior cenário ${cpu.toFixed(1)} % de um núcleo`);
process.exit(falhas || mudos > 6 ? 1 : 0);
