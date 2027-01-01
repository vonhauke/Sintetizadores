// Gera a página do plugin a partir de jupiter8/index.html, sem alterar a original.
// Uso: node gera-painel.mjs <pasta de saída>
import { abre, escreve } from '../comum/painel.mjs';
const LARGURA = 2580, ALTURA = 1130;                       // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha } = abre('jupiter8/index.html');
moldura('Clone do Roland Jupiter-8', 'Monza 8', LARGURA, ALTURA, `.zoom{display:none!important}
.rolagem{overflow:hidden!important}
.estado{margin:0}
`);
bloco('  <footer>', '</div>\n\n<!-- Motor de som', '');
// armazenamento e áudio passam para o plugin: os controles das duas seções e os globais são parâmetros; memórias e seleção vão como texto
troca('const $ = id => document.getElementById(id);', `const $ = id => document.getElementById(id);
const localStorage = PONTE.armazem, LADO = ['u', 'l'];
const doLado = (s, p) => Object.fromEntries(Object.entries(p).map(([k, v]) => [LADO[s] + k, v]));
function manda(m) {
  if (m.t === 'g') PONTE.param(m.k, m.v);
  else if (m.t === 'gs') PONTE.difere(m.g);
  else if (m.t === 'sp') PONTE.param(LADO[m.s] + m.k, m.v);
  else if (m.t === 'patch') PONTE.difere(doLado(m.s, m.p));
  else if (m.t === 'arpMode') PONTE.difere({ arpMode: m.v, arpRange: 4, uassign: 1, lassign: 1 });
  else PONTE.manda(m);
}`);
bloco('let ctx = null, no = null', 'function mandaTudo() {', '');
bloco('function ligaAudio() {', '/* ---------- painel: geometria', '');
// tamanho fixo: quem encolhe é a janela
bloco('let modoZoom = ', '/* ---------- teclado (tela e computador)', "$('moldura').style.width = '2500px'; $('moldura').style.height = '890px';\n\n");
bloco("$('zoom-ajusta').setAttribute('aria-pressed', modoZoom", 'aplicaZoom(); repinta();', '');
// as teclas acesas vêm do plugin; segurar SPLIT e tocar uma tecla continua valendo no painel
troca("function nota(n, v, origem = 'tela') {", 'function nota(n, v) {');
troca("  if (v && origem !== 'midi' && selPasso >= 0) { st.seq.passos[selPasso] = { n: limita(n, 36, 96), m: 'n' }; selPasso = (selPasso + 1) % 16; pintaSeq(); salva(); }\n", '');
bloco('  cont[n] = (cont[n] || 0) + (v ? 1 : -1);', "}\nT.addEventListener('pointerdown'", "  manda({ t: v ? 'on' : 'off', n });\n");
troca('const teclas = {}, cont = {}, T', 'const teclas = {}, T');
bloco('const MAPA = {', '/* ---------- salvamento automático', '');
// salvamento
bloco('  tSalva = setTimeout(() => { try {', '}\nfunction carregaSalvo', `  tSalva = setTimeout(() => {
    localStorage.setItem(CHAVE + ':estado', JSON.stringify({ edit: st.edit, num: st.num, manualP: st.manualP, manual: st.manual, editado: st.editado }));
    localStorage.setItem(CHAVE + ':patches', JSON.stringify({ mem: st.mem, pre: st.pre }));
  }, 0);
`);
bloco('function carregaSalvo() {', '/* ---------- nome do patch e fita', '');
// a fita usa as janelas de arquivo do plugin
bloco('    const txt = dadosFita(); let baixou', "  fitaModo = id; const inp", `    ledCheck().classList.remove('on'); PONTE.emite({ t: 'salvaArquivo', nome: 'jupiter8-memoria.json', d: dadosFita() }); return;
  }
`);
troca("fitaModo = id; const inp = $('fita-arq'); inp.value = ''; inp.click();", "fitaModo = id; PONTE.emite({ t: 'abreArquivo' });");
bloco("$('fita-arq').addEventListener('change'", '  const bom = d &&', 'function recebeFita(txt) {\n  let d = null; try { d = JSON.parse(txt); } catch (x) {}\n');
troca(": 'VERIFY: o arquivo confere com a memória.'); }\n});", ": 'VERIFY: o arquivo confere com a memória.'); }\n}");
// sem sequenciador (no Live as notas vêm dos clipes) e sem MIDI próprio (o Live já liga qualquer parâmetro a um controlador)
bloco('      <button type="button" class="bp" id="seq-play"', '      <button type="button" class="bp perigo" id="zerar"', '');
bloco('    <div class="passos-rol">', '    <p class="estado"', '');
bloco('/* ---------- sequenciador de 16 passos', '/* ---------- Zerar:', '');
bloco('/* ===================== MÓDULO MIDI', 'carregaSalvo(); pintaSeq();', '');
troca('carregaSalvo(); pintaSeq();\n', '');
troca("\n  seq: { bpm: 120, tonica: 0, escala: 'menor', passos: SEQ0() }, canal: 0 });", ' });');
bloco('function zera() {', "confirma('zerar'", `function zera() {
  manda({ t: 'panico' }); const { mem, pre, ligado } = st; st = Object.assign(estado0(), { mem, pre, ligado });
  mandaTudo(); repinta(); $('rv-patch').textContent = ''; diz('O painel voltou ao padrão. A memória de patches foi mantida.');
}
`);
troca('Confirmar: zerar painel e sequência', 'Confirmar: zerar painel');
bloco("$('power').setAttribute('aria-pressed', st.ligado);", ' });\n', "pintaPower(); PONTE.param('power', +st.ligado);");
// o que o plugin manda para a página
bloco('aplicaZoom(); repinta();', '})();\n</script>', `function pintaPower() { $('power').setAttribute('aria-pressed', st.ligado); }
repinta(); clearTimeout(tSalva);
PONTE.escala(${LARGURA}, ${ALTURA});
function recebeParams(o) {
  for (const k in o) {
    const v = Math.round(o[k] * 1000) / 1000, s = LADO.indexOf(k[0]), r = k.slice(1);
    if (k === 'power') st.ligado = !!v; else if (k in st.g) st.g[k] = v; else if (s >= 0 && r in st.pat[s]) st.pat[s][r] = v;
  }
  if (st.g.keyMode === 0) st.edit = 0;
}
PONTE.liga(m => {
  if (m.t === 'params') { recebeParams(m.p); repinta(); pintaPower(); clearTimeout(tSalva); }
  else if (m.t === 'carrega') {           // janela aberta ou projeto carregado
    st = estado0(); st.entrada = null; recebeParams(m.p);
    try { const a = JSON.parse(m.memorias || 'null'); if (a && Array.isArray(a.mem) && a.mem.length === 64) st.mem = a.mem.map(normPatch); if (a && Array.isArray(a.pre) && a.pre.length === 8) st.pre = a.pre.map(normPre); } catch (e) {}
    try {
      const s = JSON.parse(m.estado || 'null');
      if (s) {
        if (st.g.keyMode) st.edit = limita(s.edit | 0, 0, 1); if (s.num) st.num = { u: limita(s.num.u | 0, 0, 63), l: limita(s.num.l | 0, 0, 63) };
        if (Array.isArray(s.manualP) && s.manualP.length === 2) st.manualP = s.manualP.map(normPatch);
        if (Array.isArray(s.manual)) st.manual = [!!s.manual[0], !!s.manual[1]]; if (Array.isArray(s.editado)) st.editado = [!!s.editado[0], !!s.editado[1]];
      }
    } catch (e) {}
    repinta(); pintaPower(); clearTimeout(tSalva);
  }
  else if (m.t === 'arquivo') recebeFita(m.d);
  else if (m.t === 'tique') { for (const n of m.liga || []) marcaTecla(n, true); for (const n of m.desliga || []) marcaTecla(n, false); }
});
`);
escreve(fecha(), process.argv[2]);
