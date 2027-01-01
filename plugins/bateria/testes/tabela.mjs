// As vozes, os controles e as batidas iniciais vêm da página. Uso: node tabela.mjs  (refaz motor/Tabela.h)
import { readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
const aqui = p => fileURLToPath(new URL(p, import.meta.url)), h = readFileSync(aqui('../../../bateria/index.html'), 'utf8').replace(/\r\n/g, '\n');
const a = h.indexOf('  // ---------- Formatação ----------'), b = h.indexOf('  // ---------- Estado por máquina ----------');
export const maquinas = new Function(h.slice(a, b) + '\nfunction bind(f, o) { return { f: f.name, o: o }; } function withCrush(f, o) { return { f: f.name, o: o }; }\nreturn MACHINES;')();
export const ordem = ['808', '909', '606', '707'];
const N = x => String(x), q = s => JSON.stringify(s), caixaAlta = s => s.toUpperCase();
export function tabela() {
  let r = '// Gerado por testes/tabela.mjs a partir de bateria/index.html. Não editar à mão.\n#pragma once\n#include <array>\n#include <cstdint>\nnamespace bt {\n';
  const ids = []; for (const m of ordem) for (const v of maquinas[m].voices) for (const p of v.params) if (!ids.includes(p.id)) ids.push(p.id);
  r += `enum Controle { ${ids.map(caixaAlta).join(', ')}, NC };\nenum Tipo { Kick, Snare, Tom, Rim, Clap, Cowbell, Hat, Cymbal, Tamb };\n`;
  r += 'struct Par { Controle c; const char* id; const char* nome; int min, max, val; };\n// o: clique {Hz, ganho, tempo}, caixa {triangular, início, tempo}, tom {tempo}, clap {Q, intervalo} ou centro do filtro\nstruct Som { const char* id; const char* nome; Tipo tipo; std::array<double, 3> o; double ajuste; uint16_t batida; int n; std::array<Par, 8> p; };\nstruct Maquina { const char* nome; double mestre; int n; std::array<Som, 15> s; };\n';
  r += 'constexpr std::array<Maquina, 4> MAQUINAS{{\n' + ordem.map(k => { const m = maquinas[k];
    return `  {${q(k)}, ${N(m.master)}, ${m.voices.length}, {{\n` + m.voices.map(v => {
      const fn = typeof v.fn === 'function' ? { f: v.fn.name } : v.fn, o = fn.o === undefined ? [] : typeof fn.o === 'number' ? [fn.o] : Object.values(fn.o).map(x => x === 'sine' ? 0 : x === 'triangle' ? 1 : x); while (o.length < 3) o.push(0);
      const bat = (m.defaults[v.id] || []).reduce((s, i) => s | 1 << i, 0);
      return `    {${q(v.id)}, ${q(v.name)}, ${fn.f[0].toUpperCase() + fn.f.slice(1)}, {{${o.map(N).join(', ')}}}, ${N(m.trim[v.id])}, ${bat}, ${v.params.length}, {{` + v.params.map(p => `{${caixaAlta(p.id)}, ${q(p.id)}, ${q(p.label)}, ${p.min}, ${p.max}, ${p.val}}`).join(', ') + '}}}';
    }).join(',\n') + '}}}'; }).join(',\n') + '}};\n}  // namespace bt\n';
  return r;
}
export const arquivo = aqui('../motor/Tabela.h');
if (process.argv[1] === fileURLToPath(import.meta.url)) { writeFileSync(arquivo, tabela()); console.log('Tabela.h refeita'); }
