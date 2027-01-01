// A voz da página como lista de inteiros, na ordem da struct Patch do motor, e o nome de cada parâmetro. Usado pelo painel e pelos testes.
const OP = ['bp', 'ld', 'rd', 'lc', 'rc', 'rs', 'ams', 'kvs', 'ol', 'modo', 'coarse', 'fine', 'det'], GE = ['alg', 'fb', 'sync', 'lfoV', 'lfoD', 'lfoPmd', 'lfoAmd', 'lfoSync', 'lfoW', 'pms', 'tr'];
export const CAMPOS = { OP, GE };
export function plano(p) { return [...p.ops.flatMap(o => [...o.r, ...o.l, ...OP.map(k => o[k])]), ...p.pr, ...p.pl, ...GE.map(k => p[k])]; }
export function desplana(v, nome) {
  let i = 0; const q4 = () => [v[i++], v[i++], v[i++], v[i++]], cada = (o, ks) => { for (const k of ks) o[k] = v[i++]; return o; };
  const ops = [1, 2, 3, 4, 5, 6].map(() => cada({ r: q4(), l: q4() }, OP)); return cada({ nome, ops, pr: q4(), pl: q4() }, GE);
}
export function idsDaVoz() {
  const q4 = s => [1, 2, 3, 4].map(n => s + n);
  return [...[1, 2, 3, 4, 5, 6].flatMap(n => [...q4('r'), ...q4('l'), ...OP].map(k => 'op' + n + k)), ...q4('pr'), ...q4('pl'), ...GE];
}
