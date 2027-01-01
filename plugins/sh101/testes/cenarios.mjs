// Os mesmos cenários tocam na página (referencia.cjs) e no plugin (paridade.mjs). `r` anda blocos de 128 amostras a 48 kHz.
const c = [], v = o => Object.entries(o).map(([k, x]) => ['v', k, x]), add = (nome, o, passos = nota(48), extra = {}) => c.push({ nome, passos: [...v(o), ['r', 32], ...passos], ...extra });
const nota = (n, r = 64) => [['on', n, 100], ['r', 160], ['off', n], ['r', r]], so = k => ({ saw: 0, sub: 0, pulse: 0, noise: 0, [k]: .8 }), ruido = { ruido: true };
for (const k of ['saw', 'sub', 'pulse']) for (const n of [36, 48, 60, 72]) add(`${k} nota ${n}`, so(k), nota(n));
add('ruído', { ...so('noise'), vcfFreq: .7, S: 1 }, [['on', 48, 100], ['r', 1600]], ruido);
for (let m = 0; m < 3; m++) add(`sub ${m}`, { ...so('sub'), subMode: m }); for (const r of [0, 2, 3]) add(`range ${r}`, { range: r });
for (const pw of [0, .3, .8, 1]) for (let s = 0; s < 3; s++) add(`pw ${pw} fonte ${s}`, { ...so('pulse'), pw, pwmSrc: s, lfoRate: .75, vcfFreq: .7 });
for (const [k, l] of Object.entries({ vcfFreq: [0, .25, .7, 1], vcfRes: [0, .7, 1], vcfEnv: [0, 1], vcfKybd: [0, 1], A: [0, .4, .6], D: [0, .8], S: [0, 1], R: [0, .6], volume: [.3, 1], tune: [0, 1] })) for (const x of l) add(`${k} ${x}`, { [k]: x }, nota(55));
for (const w of [0, 1]) { add(`lfo ${w} no vco`, { lfoWave: w, vcoMod: .5, lfoRate: .7 }); add(`lfo ${w} no vcf`, { lfoWave: w, vcfMod: .7, lfoRate: .7 }, nota(48), { limite: 5 }); }   // filtro aos saltos: poucas amostras de diferença mudam o transiente
add('vca gate', { vcaMode: 1 }); add('bender', { bend: 1, bendVco: .6, bendVcf: .5 }); add('bender embaixo', { bend: -.5, bendVco: 1, bendVcf: 1 });
for (let t = 0; t < 3; t++) add(`trigger ${t} ligadas`, { trig: t, S: .1, D: .3, lfoRate: .65 }, [['on', 48, 100], ['r', 96], ['on', 55, 100], ['r', 96], ['off', 55], ['r', 64], ['off', 48], ['r', 32]]);
for (let q = 0; q < 3; q++) add(`portamento ${q}`, { portaSw: q, porta: .5 }, [...nota(36, 32), ['on', 60, 100], ['r', 64], ['on', 48, 100], ['r', 96], ['off', 48], ['off', 60], ['r', 32]]);
for (const t of [0, 2]) add(`transpose ${t}`, { transpose: t });
export const cenarios = c;
