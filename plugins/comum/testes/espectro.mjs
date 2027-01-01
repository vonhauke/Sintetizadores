// Compara o som do plugin com o que o navegador produziu na página (testes/referencia.json, feito por referencia.cjs).
// Nível por faixa de um terço de oitava, em janelas de 85 ms. O render repõe os atrasos do navegador (nos::imitaAtrasos).
import { execFile } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { cpus, tmpdir } from 'node:os';
import { join } from 'node:path';
import { promisify } from 'node:util';
export const FS = 48000, N = 4096;
const LIM = Array.from({ length: 29 }, (_, i) => 25 * 2 ** (i / 3));
function fft(re, im) {
  for (let i = 1, j = 0; i < N; i++) { let b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { [re[i], re[j]] = [re[j], re[i]]; [im[i], im[j]] = [im[j], im[i]]; } }
  for (let l = 2; l <= N; l <<= 1) for (let k = 0; k < l / 2; k++) { const c = Math.cos(-2 * Math.PI * k / l), s = Math.sin(-2 * Math.PI * k / l); for (let i = k; i < N; i += l) { const j = i + l / 2, x = re[j] * c - im[j] * s, y = re[j] * s + im[j] * c; re[j] = re[i] - x; im[j] = im[i] - y; re[i] += x; im[i] += y; } }
}
/* níveis em dB (décimos) por janela e faixa; `media`: uma linha só, para sons com ruído */
export function niveis(x, media = false) {
  const q = Math.floor(x.length / N), E = [];
  for (let w = 0; w < q; w++) {
    const re = new Float64Array(N), im = new Float64Array(N); for (let i = 0; i < N; i++) re[i] = x[w * N + i] * (0.5 - 0.5 * Math.cos(2 * Math.PI * i / N));
    fft(re, im); const e = new Array(LIM.length - 1).fill(0);
    for (let k = 1; k < N / 2; k++) { const f = k * FS / N, b = Math.floor(3 * Math.log2(f / 25)); if (b >= 0 && b < e.length) e[b] += (re[k] ** 2 + im[k] ** 2) * 8 / 3 / N / N * 2; }
    E.push(e);
  }
  const L = media ? [E[0].map((_, b) => E.reduce((s, e) => s + e[b], 0) / q)] : E;
  return L.map(e => e.map(v => Math.round(100 * Math.log10(v + 1e-12)) / 10));
}
/* diferenças nas faixas que se ouvem: até 40 dB abaixo da mais forte da janela e acima de -70 dB */
export function difere(a, b) {
  const d = []; a.forEach((l, w) => { const m = Math.max(...l, ...b[w]), ta = 10 * Math.log10(l.reduce((s, v) => s + 10 ** (v / 10), 0)), tb = 10 * Math.log10(b[w].reduce((s, v) => s + 10 ** (v / 10), 0));
    if (m > -60) d.push(ta - tb); l.forEach((v, k) => { const t = Math.max(v, b[w][k]); if (t > m - 40 && t > -70) d.push(v - b[w][k]); }); });
  return d;
}
export async function compara({ exe, cenarios, referencia, limite = 1.5, limiteMedio = 0.35 }) {
  const ref = JSON.parse(readFileSync(referencia, 'utf8')), dir = mkdtempSync(join(tmpdir(), 'espectro-')), roda = promisify(execFile); let falhas = 0, pior = 0, cpu = 0, i = 0; const todas = [];
  const um = async k => {
    const c = cenarios[k], arq = join(dir, k + '.f32'); const pr = roda(exe, [arq]); pr.child.stdin.end(FS + '\n' + c.passos.map(p => p.join(' ')).join('\n') + '\n'); const { stdout } = await pr;
    const b = readFileSync(arq), f = new Float32Array(b.buffer, b.byteOffset, b.length / 4), x = new Float64Array(f.length / 2); for (let j = 0; j < x.length; j++) x[j] = f[(j >> 7) * 256 + (j & 127)];
    if (!ref[c.nome]) throw new Error('falta a referência de ' + c.nome); const a = niveis(x, c.ruido), r = ref[c.nome].slice(0, a.length), d = difere(a.slice(0, r.length), r).map(Math.abs);
    const max = Math.max(0, ...d), med = d.reduce((s, v) => s + v, 0) / (d.length || 1); pior = Math.max(pior, max); todas.push(med); cpu = Math.max(cpu, +stdout);
    if (!d.length || max > (c.limite ?? (c.ruido ? 3 : limite)) || med > (c.medio ?? (c.ruido ? 1 : limiteMedio))) { falhas++; console.log(`FALHOU ${c.nome}: pior faixa ${max.toFixed(1)} dB, média ${med.toFixed(2)} dB`); }
  };
  await Promise.all(Array.from({ length: cpus().length }, async () => { while (i < cenarios.length) await um(i++); })); rmSync(dir, { recursive: true });
  console.log(`${cenarios.length} cenários, ${falhas} falha(s); pior faixa ${pior.toFixed(1)} dB; média ${(todas.reduce((s, v) => s + v, 0) / todas.length).toFixed(2)} dB; CPU no pior cenário ${cpu.toFixed(1)} %`);
  if (falhas) process.exit(1);
}
