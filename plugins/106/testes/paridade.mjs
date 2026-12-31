// Compara o motor em C++ com o da página, cenário a cenário. Uso: node paridade.mjs <caminho do render>
import { readFileSync, mkdtempSync, rmSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { carregaMotor } from '../../../tests/medicao/106/motor.mjs';
const PAGINA = '106-original/index.html', LIMITE = -100, exe = process.argv[2];
const Motor = carregaMotor(PAGINA);
const FAB = readFileSync(new URL('../../../' + PAGINA, import.meta.url), 'utf8').match(/[0-9a-f]{100,}/gi).join('');
if (FAB.length !== 128 * 36) throw new Error('memórias de fábrica: tamanho inesperado ' + FAB.length);
const ORDEM = ['lfoRate', 'lfoDelay', 'dcoLfo', 'pwm', 'noise', 'vcfFreq', 'vcfRes', 'vcfEnv', 'vcfLfo', 'vcfKybd', 'vcaLevel', 'envA', 'envD', 'envS', 'envR', 'sub'];
const fabrica = i => {
  const b = FAB.substr(i * 36, 36).match(/../g).map(x => parseInt(x, 16)), p = {}; ORDEM.forEach((k, j) => { p[k] = b[j] & 127; });
  const [s, t] = b.slice(16);
  return { ...p, range: s & 4 ? 2 : s & 2 ? 1 : 0, pulse: s >> 3 & 1, saw: s >> 4 & 1, chorus: s & 32 ? 0 : s & 64 ? 1 : 2, pwmMan: t & 1, envNeg: t >> 1 & 1, vcaGate: t >> 2 & 1, hpf: 3 - (t >> 3 & 3) };
};
const ps = o => Object.entries(o).map(([k, v]) => ['p', k, v]);
const toca = [['on', 48], ['r', 40], ['on', 55], ['on', 63], ['r', 150], ['off', 55], ['r', 60], ['off', 48], ['off', 63], ['r', 120]];
const cen = [];
for (let i = 0; i < 128; i++) cen.push([`fábrica ${'AB'[i >> 6]}${(i >> 3 & 7) + 1}${(i & 7) + 1}`, 48000, [...ps(fabrica(i)), ...toca]]);
for (const fs of [44100, 96000]) cen.push([`fábrica A11 a ${fs} Hz`, fs, [...ps(fabrica(0)), ...toca]]);
for (const a of [0, 1, 2]) cen.push([`vozes, modo ${a}: roubo e pedal`, 48000, [...ps({ ...fabrica(8), assign: a, envR: 70 }),
  ...[40, 43, 47, 50, 54, 57, 61, 64].flatMap(n => [['on', n], ['r', 12]]), ['pedal', 1], ['off', 64], ['off', 40], ['r', 30], ['pedal', 0], ['r', 40], ['off', 61], ['r', 80], ['on', 60], ['r', 60]]]);   // o pânico fica de fora: na página ele deixa a nota soando; aqui foi corrigido (teste_execucao.cpp)
cen.push(['portamento, bender e LFO TRIG', 48000, [...ps({ ...fabrica(3), porta: 60, portaOn: 1, assign: 1, bendDco: 1, bendVcf: 0.5 }), ['on', 40], ['r', 60], ['off', 40], ['on', 64], ['r', 60], ['p', 'bend', 0.7], ['r', 60], ['p', 'bend', -1], ['p', 'lfoTrig', 1], ['r', 120], ['p', 'bend', 0], ['r', 40]]]);
cen.push(['controles mudando com a nota presa', 48000, [...ps(fabrica(20)), ['on', 45], ...Array.from({ length: 60 }, (_, i) => [['p', 'vcfFreq', i * 2], ['p', 'vcfRes', 127 - i], ['p', 'hpf', i >> 4], ['p', 'chorus', i % 20 > 9 ? 1 + (i & 1) : 0], ['r', 6]]).flat()]]);

const dir = mkdtempSync(join(tmpdir(), 'paridade-')); let falhas = 0, pior = -999, cpu = 0;
for (const [nome, fs, ev] of cen) {
  const m = new Motor(fs), blocos = [];
  for (const [c, a, b] of ev) {
    if (c === 'r') for (let i = 0; i < a; i++) { const L = new Float32Array(128), R = new Float32Array(128); m.process(L, R, 128); blocos.push(L, R); }
    else m.msg(c === 'p' ? { t: 'p', k: a, v: b } : c === 'pedal' ? { t: c, v: a } : { t: c, n: a });
  }
  const arq = join(dir, 'x.f32'), r = spawnSync(exe, [arq], { input: fs + '\n' + ev.map(e => e.join(' ')).join('\n'), encoding: 'utf8' });
  if (r.status !== 0) throw new Error(`render falhou em "${nome}": ${r.status} ${r.stderr}`);
  const buf = readFileSync(arq), y = new Float32Array(buf.buffer, buf.byteOffset, buf.length / 4); let s = 0, e = 0, i = 0;
  if (y.length !== blocos.length * 128) throw new Error('tamanho diferente em ' + nome);
  for (const B of blocos) for (const x of B) { s += x * x; e += (x - y[i++]) ** 2; }
  if (!(s > 0)) throw new Error('cenário mudo: ' + nome);
  const dB = 10 * Math.log10(e / s + 1e-20); pior = Math.max(pior, dB); cpu = Math.max(cpu, +r.stdout);
  if (!(dB < LIMITE)) { falhas++; console.log(`FORA  ${nome}: ${dB.toFixed(1)} dB`); }
}
rmSync(dir, { recursive: true });
console.log(`${cen.length} cenários, ${falhas} fora do limite de ${LIMITE} dB; pior diferença ${pior.toFixed(1)} dB; CPU no pior cenário ${cpu.toFixed(1)} % de um núcleo`);
process.exit(falhas ? 1 : 0);
