// Os mesmos cenários tocam na página (referencia.cjs) e no plugin (paridade.mjs). `r` anda blocos de 128 amostras a 48 kHz.
const c = [], v = o => Object.entries(o).map(([k, x]) => ['v', k, x]), add = (nome, o, passos = nota(48), extra = {}) => c.push({ nome, passos: [...v(o), ['r', 32], ...passos], ...extra });
const nota = (n, r = 64) => [['on', n, 100], ['r', 160], ['off', n], ['r', r]], so = (i, o = {}) => ({ on1: 0, on2: 0, on3: 0, ['on' + i]: 1, ...o }), ruido = { ruido: true };
for (let w = 0; w < 6; w++) for (const n of [36, 60]) add(`onda ${w} nota ${n}`, so(1, { w1: w, cutoff: .8 }), nota(n));
for (let r = 1; r < 6; r++) add(`range ${r}`, so(2, { r2: r })); add('osc 3 sem teclado', so(3, { osc3k: 0, r3: 3 }), nota(40)); add('três osciladores', { f2: .51, f3: .497 });
for (const noise of [0, 1]) add(`ruído ${noise}`, so('N', { vn: .8, noise, cutoff: .8, lS: 1, contour: 0 }), [['on', 48, 100], ['r', 1600]], ruido);
for (const [k, l] of Object.entries({ cutoff: [0, .3, .8, 1], emph: [0, .6, 1], contour: [0, 1], fA: [.4, .6], fD: [0, .8], fS: [0, 1], lA: [.4, .6], lD: [0, .8], lS: [0, 1], volume: [.2, 1], tune: [0, 1], f2: [.2, 1], v1: [0, 1] })) for (const x of l) add(`${k} ${x}`, { [k]: x }, nota(50));
add('sem teclado no filtro', { kb1: 0, kb2: 0 }, nota(72)); add('decay desligado', { decayOn: 0 }); add('a440', { a440: 1 }); add('sem saída', { mainOut: 0, a440: 1 });
const mod = { modWheel: .6, modMix: 1, lfoRate: .6 }; add('lfo nos osciladores', { ...mod, oscMod: 1 }); add('lfo no filtro', { ...mod, filtMod: 1 });
add('osc 3 no filtro', { ...so(1), modWheel: .5, modMix: 0, filtMod: 1, osc3k: 0, r3: 1 }); add('envelope nos osciladores', { modWheel: .5, modMix: 0, modA: 1, oscMod: 1 });
add('roda de pitch', { bend: .8 }); add('ligadas com glide', { glideOn: 1, glide: .5, lS: .3 }, [...nota(36, 32), ['on', 48, 100], ['r', 64], ['on', 60, 100], ['r', 96], ['off', 60], ['r', 96], ['off', 48], ['r', 64]]);
export const cenarios = c;
