// Gera a página do plugin a partir de cz101/index.html, sem alterar a original.
// Uso: node gera-painel.mjs <pasta de saída>
import { abre, escreve } from '../comum/painel.mjs';
import { plano, desplana, idsDoTom } from './plano.mjs';
const LARGURA = 1890, ALTURA = 760;                        // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha } = abre('cz101/index.html');
const titulo = 'Clone do Casio CZ-101';
moldura(titulo, 'Monza CZ', LARGURA, ALTURA, `.acessorios .barra{margin:0!important}
.estado{margin:0}
`);
bloco('  <footer>', '</div>\n\n<!-- Motor de som', '');
// armazenamento e áudio passam para o plugin: o timbre e os globais são parâmetros; memórias e seleção vão como texto
troca('const $ = id => document.getElementById(id);', `const $ = id => document.getElementById(id);
const localStorage = PONTE.armazem;
${plano}
${desplana}
const IDS = (${idsDoTom})();`);
bloco("let ctx = null, no = null", "const barra = $('audio-bar');", 'const manda = m => PONTE.manda(m);\n');
bloco('function pintaBarra() {', '/* ---------- visor: telas', `function estadoParaMotor() {
  const o = {}; plano(st.tom).forEach((v, i) => { o[IDS[i]] = v; }); PONTE.difere(Object.assign(o, st.g, { vol: st.vol })); salva();
}

`);
bloco('  tSalva = setTimeout(() => { try {', '}\nfunction carregaSalvo', `  tSalva = setTimeout(() => {
    localStorage.setItem(CHAVE + ':estado', JSON.stringify({ banco: st.banco, slot: st.slot, nome: st.tom.nome, orig: st.orig, mod: st.mod, cmp: st.cmp, edit: st.edit, tom2: plano(st.tom2), nome2: st.tom2.nome }));
    localStorage.setItem(CHAVE + ':patches', JSON.stringify(st.mem));
  }, 0);
`);
bloco('function carregaSalvo() {', '/* ---------- Hold ---------- */', '');
troca("st.bend = 0; manda({ t: 'p', k: 'bend', v: 0 }); pinta();", "st.bend = 0; PONTE.param('bend', 0); pinta();");
troca("if (Math.abs(st.bend) < 0.04) st.bend = 0; manda({ t: 'p', k: 'bend', v: st.bend }); pinta(); },\n", "if (Math.abs(st.bend) < 0.04) st.bend = 0; PONTE.param('bend', st.bend); pinta(); },\n");
troca("/ (r.height - 28), 0, 1) * 100) / 100; manda({ t: 'p', k: 'vol', v: st.vol });", "/ (r.height - 28), 0, 1) * 100) / 100; PONTE.param('vol', st.vol);");
troca("if (saida) saida.gain.value = st.ligado ? 1 : 0; if (!st.ligado) { manda({ t: 'panico' }); } pinta();", "PONTE.param('power', +st.ligado); pinta();");
// o Hold vive no plugin, e as teclas acesas vêm dele
bloco('const cont = {}, presas', "const T = $('teclado');", 'function nota(n, v) { if (st.ligado) manda({ t: v ? \'on\' : \'off\', n }); }\n');
bloco("$('hold').addEventListener('click', () => {", '/* ---------- sequenciador de 16 passos', "const poeHold = v => { st.hold = !!v; $('hold').setAttribute('aria-pressed', st.hold); PONTE.param('hold', +st.hold); };\n$('hold').addEventListener('click', () => poeHold(!st.hold));\n\n");
// sem sequenciador (no Live as notas vêm dos clipes) e sem MIDI próprio (o Live já liga qualquer parâmetro a um controlador)
bloco('      <button type="button" class="bp" id="seq-play"', '      <button type="button" class="bp" id="hold"', '');
bloco('    <div class="passos-rol">', '    <p class="estado"', '');
bloco('/* ---------- sequenciador de 16 passos', '/* ---------- Zerar:', '');
bloco('/* ===================== MÓDULO MIDI', 'carregaSalvo();', '');
troca(" const sc = $('midi-canal'); if (sc && sc.options.length && sc.value !== String(st.midi.canal)) sc.value = String(st.midi.canal);\n", '');
troca("  seq: { bpm: 120, tonica: 0, escala: 'menor', passos: SEQ0() }, hold", '  hold');
bloco('function zera() {', "confirma('zerar'", `function zera() {
  manda({ t: 'panico' }); const { mem, midi, ligado } = st; st = Object.assign(estado0(), { mem, midi, ligado });
  st.tom = norm(DD.PRESETS[0]); st.orig = norm(st.tom); st.tom2 = norm(DD.PRESETS[0]);
  poeHold(0); estadoParaMotor(); PONTE.param('bend', 0); pinta(); diz('O painel voltou ao padrão. As memórias foram mantidas.');
}
`);
troca('Confirmar: zerar painel e sequência', 'Confirmar: zerar painel');
// teclado do computador: desligado, para não disputar com os atalhos do Live
bloco('const MAPA = {', '/* ---------- salvamento automático', '');
// o que o plugin manda para a página
bloco('carregaSalvo();', '})();\n</script>', `pinta(); clearTimeout(tSalva);
PONTE.escala(${LARGURA}, ${ALTURA});
function recebeParams(o) {
  const v = plano(st.tom); let mexeu = false;
  IDS.forEach((k, i) => { if (k in o && v[i] !== Math.round(o[k])) { v[i] = Math.round(o[k]); mexeu = true; } });
  if (mexeu) st.tom = norm(desplana(v, st.tom.nome));
  for (const k in o) {
    if (k in st.g) st.g[k] = Math.round(o[k]);
    else if (k === 'vol' || k === 'bend') st[k] = Math.round(o[k] * 100) / 100;
    else if (k === 'power') st.ligado = !!o[k]; else if (k === 'hold') poeHold(o[k]);
  }
  return mexeu;
}
PONTE.liga(m => {
  if (m.t === 'params') { if (recebeParams(m.p)) st.mod = true; pinta(); clearTimeout(tSalva); }
  else if (m.t === 'carrega') {           // janela aberta ou projeto carregado
    st = estado0(); st.orig = norm(st.tom); st.tom2 = norm(DD.PRESETS[0]); recebeParams(m.p);
    try { const a = JSON.parse(m.memorias || 'null'); for (const b of ['int', 'car']) if (a && Array.isArray(a[b]) && a[b].length === 16) st.mem[b] = a[b].map(norm); } catch (e) {}
    try {
      const s = JSON.parse(m.estado || 'null');
      if (s) {
        if (['pre', 'int', 'car'].includes(s.banco)) st.banco = s.banco;
        st.slot = limita(s.slot | 0, 0, 15); st.meia = st.slot >= 8 ? 1 : 0; st.mod = !!s.mod;
        if (s.nome) st.tom.nome = String(s.nome).slice(0, 16); if (s.orig) st.orig = norm(s.orig); if (s.cmp && s.edit) { st.cmp = true; st.edit = norm(s.edit); }
        if (Array.isArray(s.tom2) && s.tom2.length === IDS.length) st.tom2 = norm(desplana(s.tom2, s.nome2));
      }
    } catch (e) {}
    pinta(); clearTimeout(tSalva);
  }
  else if (m.t === 'tique') { for (const n of m.liga || []) marcaTecla(n, true); for (const n of m.desliga || []) marcaTecla(n, false); }
});
`);
escreve(fecha(), process.argv[2]);
