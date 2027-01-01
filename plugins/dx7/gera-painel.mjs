// Gera a página do plugin a partir de dx7/index.html, sem alterar a original.
// Uso: node gera-painel.mjs <pasta de saída>
import { abre, escreve } from '../comum/painel.mjs';
import { plano, desplana, idsDaVoz, CAMPOS } from './plano.mjs';
const LARGURA = 2165, ALTURA = 950;                        // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha } = abre('dx7/index.html');
moldura('Clone do sintetizador FM de seis operadores', 'Monza 7', LARGURA, ALTURA, `.acessorios .barra{margin:0 0 6px!important}
.estado{margin:0}
`);
bloco('  <footer>', '</div>\n\n<!-- Motor de som', '');
// armazenamento e áudio passam para o plugin: a voz e as funções são parâmetros; memórias e seleção vão como texto
troca('const $ = id => document.getElementById(id);', `const $ = id => document.getElementById(id);
const localStorage = PONTE.armazem;
const { OP, GE } = ${JSON.stringify(CAMPOS)};
${plano}
${desplana}
const IDS = (${idsDaVoz})();
const FUNCOES = ['tune', 'mono', 'bendRange', 'bendStep', 'portaModo', 'gliss', 'portaTime'], CONTROLES = ['wheel', 'foot', 'breath', 'at'], DESTINOS = ['range', 'pitch', 'amp', 'bias'];
const idCtl = (c, d) => c + d[0].toUpperCase() + d.slice(1);`);
bloco('let ctx = null, no = null', 'function pintaBarra()', `const manda = m => { if (m.t === 'ctl') PONTE.param(m.k, m.v); else if (m.t === 'sus') PONTE.param('hold', +m.on); else PONTE.manda(m); };
const mandaVoz = p => PONTE.difere(Object.fromEntries(plano(p).map((v, i) => [IDS[i], v])));
const enviaPatch = () => { st.comp = false; mandaVoz(st.ed); PONTE.difere(Object.fromEntries(st.opOn.map((v, i) => ['opOn' + (i + 1), +!!v]))); salva(); };
const enviaG = () => {
  const o = { vol: st.vol }; for (const k of FUNCOES) o[k] = st.g[k]; for (const c of CONTROLES) for (const d of DESTINOS) o[idCtl(c, d)] = st.g.ctl[c][d];
  PONTE.difere(o); salva();
};
`);
bloco('function pintaBarra()', '/* ====================================================== construção do painel', '');
troca('  desbloqueia();\n  if (id ===', '  if (id ===');
// no COMPARE o motor recebe a voz guardada; a voz em edição fica no projeto
troca("manda({ t: 'patch', p: st.comp ? clone(bancoAtual()[st.cur]) : mascarado() });", 'mandaVoz(st.comp ? bancoAtual()[st.cur] : st.ed); salva();');
bloco('  tSalva = setTimeout(() => { try {', '}\nfunction carregaSalvo', `  tSalva = setTimeout(() => {
    localStorage.setItem(CHAVE + ':estado', JSON.stringify({ banco: st.banco, cur: st.cur, nome: st.ed.nome, editado: st.editado, prot: st.prot, vel: st.vel, comp: st.comp, edit: st.comp ? st.ed : null }));
    localStorage.setItem(CHAVE + ':patches', JSON.stringify({ mem: st.mem, cart: st.cart }));
  }, 0);
`);
bloco('function carregaSalvo() {', 'function diz(t)', '');
// as teclas acesas vêm do plugin
bloco('const tocando = {};', '{ const noteDe = e =>', `function marcaTecla(n, v) { if (teclasEl[n]) teclasEl[n].classList.toggle('on', v); }
function nota(n, on, vel) {
  if (on && st.transp) { st.ed.tr = lim(84 - n, 0, 48); mudou(); mostraParam(E[31]); return; }
  manda(on ? { t: 'on', n, v: vel || 100 } : { t: 'off', n });
}
`);
// teclado do computador: desligado, para não disputar com os atalhos do Live
bloco('/* teclado do computador: uma oitava', '/* ====================================================== parâmetros de edição', '');
// sem sequenciador (no Live as notas vêm dos clipes) e sem MIDI próprio (o Live já liga qualquer parâmetro a um controlador)
bloco('      <button type="button" class="bp" id="seq-play"', '      <button type="button" class="bp" id="hold"', '');
bloco('    <div class="passos-rol">', '    <div class="barra" style="margin-top:14px">\n      <label class="campo">Velocidade', '');
bloco('    <div class="barra" style="margin-top:14px">\n      <button type="button" class="bp" id="midi-ativar"', '    <p class="estado"', '');
bloco('const ESCALAS = {', 'st.seq = seqPadrao();', '');
troca("st.seq = seqPadrao(); st.hold = false; st.vel = 100; st.oitava = 60; st.cc", 'st.hold = false; st.vel = 100; st.cc');
troca('let selPasso = -1;\n', '');
bloco('/* ---------- sequenciador de 16 passos', '/* ---------- Zerar:', '');
troca("  seqPara(); manda({ t: 'panico' }); for (const n in tocando) nota(+n, false); selPasso = -1;", "  manda({ t: 'panico' });");
troca('st.oitava = 60; st.cc = { foot: 0, breath: 0, at: 0 }; st.seq = seqPadrao(); st.sub', 'st.cc = { foot: 0, breath: 0, at: 0 }; st.sub');
troca(" $('midi-canal').value = '0';", '');
troca('mostraPlay(); pintaSeq(); salva();\n  diz(\'Painel, controles e sequência voltaram ao padrão. As memórias INTERNAL e CARTRIDGE e as ligações MIDI foram mantidas.\');', "mostraPlay(); salva();\n  diz('Painel e controles voltaram ao padrão. As memórias INTERNAL e CARTRIDGE foram mantidas.');");
troca('Confirmar: zerar painel e sequência', 'Confirmar: zerar painel');
bloco('/* ===================== MIDI ===================== */', '/* ====================================================== arranque', '');
troca("set: v => { st.g.canal = v; const s = document.getElementById('midi-canal'); if (s) s.value = String(v); }", 'set: v => { st.g.canal = v; }');
// o que o plugin manda para a página
bloco("marcaAlg(); pintaAlgGrande(); mostraPlay(); luzes(); pintaSeq(); diz('');", '})();\n</script>', `PONTE.escala(${LARGURA}, ${ALTURA});
const redesenha = () => {                  // mantém a tela em que o painel está
  marcaAlg(); pintaAlgGrande(); pintaLed(); luzes(); sVol.set(st.vol, false); for (const k in st.cc) $('ctl-' + k).value = Math.round(st.cc[k] * 99);
  if (st.modo === 'play') mostraPlay(); else if (st.param && !st.pend) mostraParam(st.param.d, st.param.tabela);
};
function recebeParams(o) {
  const v = plano(st.ed); let mexeu = false;
  IDS.forEach((k, i) => { if (k in o && v[i] !== Math.round(o[k])) { v[i] = Math.round(o[k]); mexeu = true; } });
  if (mexeu) st.ed = DD.norm(desplana(v, st.ed.nome));
  for (const k of FUNCOES) if (k in o) st.g[k] = Math.round(o[k]);
  for (const c of CONTROLES) for (const d of DESTINOS) if (idCtl(c, d) in o) st.g.ctl[c][d] = Math.round(o[idCtl(c, d)]);
  for (const c in st.cc) if (c in o) st.cc[c] = o[c];
  for (let i = 0; i < 6; i++) if ('opOn' + (i + 1) in o) st.opOn[i] = Math.round(o['opOn' + (i + 1)]);
  if ('vol' in o) st.vol = o.vol; if ('bend' in o) rPitch.set(o.bend, false); if ('wheel' in o) rMod.set(o.wheel, false); if ('hold' in o) setHold(o.hold > 0.5);
  return mexeu;
}
mostraPlay(); diz('');
PONTE.liga(m => {
  if (m.t === 'params') { if (recebeParams(m.p)) st.editado = true; redesenha(); clearTimeout(tSalva); }
  else if (m.t === 'carrega') {            // janela aberta ou projeto carregado
    st.mem = novoBanco(); st.cart = novoBanco(); st.prot = { int: false, cart: false }; st.banco = 'int'; st.cur = 0; st.editado = st.comp = false; st.modo = 'play'; st.param = st.pend = null; st.op = 0; st.vel = 100;
    st.ed = clone(st.mem[0]); recebeParams(m.p);
    try { const a = JSON.parse(m.memorias || 'null'); for (const b of ['mem', 'cart']) if (a && Array.isArray(a[b]) && a[b].length === 32) st[b] = a[b].map(x => DD.norm(x)); } catch (e) {}
    try {
      const s = JSON.parse(m.estado || 'null');
      if (s) {
        if (s.banco === 'cart') st.banco = 'cart';
        st.cur = lim(s.cur | 0, 0, 31); st.editado = !!s.editado; st.vel = lim(s.vel | 0 || 100, 1, 127); if (s.prot) st.prot = { int: !!s.prot.int, cart: !!s.prot.cart };
        if (s.nome != null) st.ed.nome = String(s.nome).slice(0, 10); if (s.comp && s.edit) { st.comp = true; st.ed = DD.norm(s.edit); }
      }
    } catch (e) {}
    $('vel-tecla').value = st.vel; $('vel-n').textContent = st.vel; redesenha(); clearTimeout(tSalva);
  }
  else if (m.t === 'tique') { for (const n of m.liga || []) marcaTecla(n, true); for (const n of m.desliga || []) marcaTecla(n, false); }
});
`);
escreve(fecha(), process.argv[2]);
