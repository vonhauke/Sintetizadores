// Os mesmos cenários tocam na página (referencia.cjs) e no plugin (paridade.mjs). `r` anda blocos de 128 amostras a 48 kHz.
const c = [], v = o => Object.entries(o).map(([k, x]) => ['v', k, x]), add = (nome, o, passos) => c.push({ nome, limite: nome === 'cutoff 0' ? 3 : undefined, passos: [...v(o), ['r', 32], ...passos] });
const nota = (n, a = 100) => [['on', n, a], ['r', 128], ['off', n], ['r', 64]];
for (const wave of [0, 1]) for (const n of [24, 36, 48, 60]) add(`onda ${wave} nota ${n}`, { wave }, nota(n));
for (const [k, l] of Object.entries({ cutoff: [0, .2, .6, .8, 1], reso: [0, .3, 1], envmod: [0, .3, 1], decay: [0, .7, 1], volume: [.3, 1], tuning: [0, 1] })) for (const x of l) add(`${k} ${x}`, { [k]: x }, nota(36));
for (const accent of [0, .5, 1]) add(`acento ${accent}`, { accent, cutoff: .5 }, [...nota(36, 120), ...nota(36)]);
add('ligadas', { cutoff: .5 }, [['on', 36, 100], ['r', 96], ['on', 48, 100], ['r', 96], ['off', 36], ['r', 32], ['off', 48], ['r', 64]]);
add('volta à anterior', { wave: 1 }, [['on', 36, 120], ['r', 96], ['on', 43, 100], ['r', 64], ['off', 43], ['r', 96], ['off', 36], ['r', 64]]);
add('controles andando', {}, [['on', 31, 100], ...[.1, .3, .5, .7, .9].flatMap(x => [['v', 'cutoff', x], ['v', 'reso', 1 - x], ['r', 48]])]);
export const cenarios = c;
