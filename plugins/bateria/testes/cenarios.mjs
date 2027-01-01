// Os mesmos cenários tocam na página (referencia.cjs) e no plugin (paridade.mjs). O ruído é o mesmo nos dois.
import { maquinas, ordem } from './tabela.mjs';
const c = [], blocos = ms => Math.ceil(Math.min(ms * 1.1 + 150, 1700) * 48 / 128);
ordem.forEach((m, i) => {
  const M = maquinas[m], tam = (v, f) => { const t = v.params.find(p => ['decay', 'tail'].includes(p.id)) || v.params.find(p => p.id === 'noiseDecay'); return blocos(f(t)); };
  for (const v of M.voices) for (const [nome, f] of [['padrão', p => p.val], ['mínimo', p => p.id === 'level' ? 60 : p.id === 'snappy' ? m === '707' ? 80 : 10 : p.min], ['máximo', p => p.max], ['misto', p => p.id === 'level' ? 40 : Math.round(p.min + (p.max - p.min) * 0.4)]])
    c.push({ nome: `${m} ${v.id} ${nome}`, passos: [['m', i], ...(nome === 'padrão' ? [] : v.params.map(p => ['v', v.id, p.id, f(p)])), ['r', 4], ['t', v.id], ['r', tam(v, f)]] });
  // a batida de exemplo, com as vozes umas sobre as outras e o limitador trabalhando
  const passos = [['m', i]]; for (let s = 0; s < 32; s++) { for (const v of M.voices) if ((M.defaults[v.id] || []).includes(s % 16)) passos.push(['t', v.id]); passos.push(['r', 47]); }
  c.push({ nome: `${m} batida`, passos });
  c.push({ nome: `${m} hat corta`, passos: [['m', i], ['t', 'oh'], ['r', 30], ['t', 'ch'], ['r', 60]] });
});
c.push({ nome: 'troca de máquina', passos: [['m', 0], ['t', 'bd'], ['t', 'cy'], ['r', 64], ['m', 3], ['t', 'bd'], ['t', 'cr'], ['r', 200]] });
c.push({ nome: 'bumbo repetido', passos: [['m', 0], ['v', 'bd', 'decay', 2000], ...Array.from({ length: 24 }, () => [['t', 'bd'], ['r', 28]]).flat()] });
// nos 8 bits da 707 o fim de cada som oscila em torno de um só degrau: um milésimo de diferença já muda o degrau
for (const x of c) if (x.nome.startsWith('707')) Object.assign(x, { limite: 9, medio: 1 });
export const cenarios = c;
