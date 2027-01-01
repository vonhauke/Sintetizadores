// O timbre da página como lista de inteiros, na ordem da struct Tom do motor, e o nome de cada parâmetro. Usado pelo painel e pelos testes.
export function plano(t) {
  const e = x => [...x.p.map(q => q[0]), ...x.p.map(q => q[1]), x.sus + 1, x.fim + 1];
  return [t.lineSel, t.oct, t.det.s > 0 ? 1 : 0, t.det.o, t.det.n, t.det.f, t.vib.w, t.vib.d, t.vib.r, t.vib.p, t.ring, t.noise,
    ...t.lines.flatMap(l => [l.w[0], l.w[1], l.kfW, l.kfA, ...e(l.dco), ...e(l.dcw), ...e(l.dca)])];
}
export function desplana(v, nome) {
  let i = 0; const x = () => Math.round(v[i++]), env = () => { const r = Array.from({ length: 8 }, x), l = Array.from({ length: 8 }, x), sus = x() - 1, fim = x() - 1; return { p: r.map((q, j) => [q, l[j]]), sus: sus > fim ? -1 : sus, fim }; };
  return { nome, lineSel: x(), oct: x(), det: { s: x() ? 1 : -1, o: x(), n: x(), f: x() }, vib: { w: x(), d: x(), r: x(), p: x() }, ring: x(), noise: x(),
    lines: [0, 1].map(() => ({ w: [x(), x()], kfW: x(), kfA: x(), dco: env(), dcw: env(), dca: env() })) };
}
export function idsDoTom() {
  const oito = [1, 2, 3, 4, 5, 6, 7, 8];
  return ['lineSel', 'oct', 'detS', 'detO', 'detN', 'detF', 'vibW', 'vibD', 'vibR', 'vibP', 'ring', 'noise',
    ...[1, 2].flatMap(l => ['w0', 'w1', 'kfW', 'kfA', ...['dco', 'dcw', 'dca'].flatMap(e => [...oito.map(n => e + 'R' + n), ...oito.map(n => e + 'L' + n), e + 'Sus', e + 'End'])].map(x => 'l' + l + x))];
}
