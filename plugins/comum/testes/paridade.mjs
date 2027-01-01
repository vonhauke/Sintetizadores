// Compara um motor em C++ com o da página. Cada cenário é [nome, fs, eventos]; cada evento é [comando, ...argumentos].
// 'r' rende blocos de 128; os outros viram mensagem do motor JavaScript por `msg` e uma linha de texto para o render.
import { readFileSync, mkdtempSync, rmSync } from 'node:fs';
import { spawn } from 'node:child_process';
import { availableParallelism, tmpdir } from 'node:os';
import { join } from 'node:path';

export function sorteio(semente) { let s = semente >>> 0; return n => (s = (Math.imul(s, 1103515245) + 12345) >>> 0) / 4294967296 * n; }
export async function compara({ Motor, exe, cenarios, msg, limite = -100, mudosOk = 0, perturba, linha = x => x }) {
  const dir = mkdtempSync(join(tmpdir(), 'paridade-')); let falhas = 0, pior = -999, cpu = 0, mudos = 0, caos = 0, i = 0;
  const rendeJs = (fs, ev, mexe) => {
    const m = new Motor(fs), L = new Float32Array(128), R = new Float32Array(128), tudo = []; if (mexe) mexe(m);
    for (const [c, ...a] of ev) {
      if (c !== 'r') { m.msg(msg(c, a, m)); continue; }
      for (let b = 0; b < a[0]; b++) { L.fill(0); R.fill(0); m.process(L, R, 128); tudo.push(...L, ...R); }
    }
    return Float32Array.from(tudo);
  };
  const dif = (x, y, n = x.length) => { let s = 0, e = 0; for (let k = 0; k < n; k++) { s += x[k] * x[k]; e += (x[k] - y[k]) ** 2; } return { s, e, dB: 10 * Math.log10(e / s + 1e-20) }; };
  const um = async ([nome, fs, ev], q) => {
    const arq = join(dir, q + '.f32');
    const saida = await new Promise((ok, ruim) => {
      const p = spawn(exe, [arq]); let o = '', e = ''; p.stdout.on('data', d => { o += d; }); p.stderr.on('data', d => { e += d; });
      p.on('close', c => c === 0 ? ok(o) : ruim(new Error(`render falhou em "${nome}": ${c} ${e}`)));
      p.stdin.end(fs + '\n' + ev.map(x => linha(x).join(' ')).join('\n'));
    });
    const buf = readFileSync(arq), y = new Float32Array(buf.buffer, buf.byteOffset, buf.length / 4), x = rendeJs(fs, ev);
    rmSync(arq);
    if (x.length !== y.length) throw new Error('tamanho diferente em ' + nome);
    const { s, e, dB } = dif(x, y);
    if (!Number.isFinite(s) || !Number.isFinite(e)) { falhas++; console.log(`NaN   ${nome}`); return; }
    if (!(s > 1e-9)) { mudos++; if (!(e < 1e-12)) { falhas++; console.log(`mudo com diferença: ${nome}`); } return; }
    cpu = Math.max(cpu, +saida);
    if (dB < limite) { pior = Math.max(pior, dB); return; }
    // Ligações em que um oscilador modula o outro podem ser caóticas: uma diferença na 16ª casa decimal cresce sozinha.
    // Só é aceito se o próprio motor da página, perturbado nessa casa, também se afastar de si mesmo; e aí o começo tem de ser igual e o nível também.
    if (perturba) {
      const z = rendeJs(fs, ev, perturba), proprio = dif(x, z).dB, nivel = 10 * Math.log10(dif(y, x).s / s);
      let n = 0; while (n < x.length && Math.abs(x[n] - y[n]) < 1e-6) n++;
      if (proprio > limite && Math.abs(nivel) < 1.5 && n >= 256 * 4) { caos++; return; }
      console.log(`  perturbado: ${proprio.toFixed(1)} dB; nível ${nivel.toFixed(2)} dB; igual por ${n} amostras`);
    }
    falhas++; console.log(`FORA  ${nome}: ${dB.toFixed(1)} dB`);
  };
  await Promise.all(Array.from({ length: Math.min(8, availableParallelism()) }, async () => { while (i < cenarios.length) { const q = i++; await um(cenarios[q], q); } }));
  rmSync(dir, { recursive: true });
  if (mudos > mudosOk) falhas++;
  console.log(`${cenarios.length} cenários (${mudos} mudos nos dois motores${caos ? `, ${caos} caóticos também na página` : ''}), ${falhas} falha(s) com limite de ${limite} dB; pior diferença ${pior.toFixed(1)} dB; CPU no pior cenário ${cpu.toFixed(1)} % de um núcleo`);
  process.exit(falhas ? 1 : 0);
}
