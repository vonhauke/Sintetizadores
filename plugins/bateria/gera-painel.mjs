// Gera a página do plugin a partir de bateria/index.html, sem alterar a original. Uso: node gera-painel.mjs <pasta de saída>
import { abre, escreve } from '../comum/painel.mjs';
const LARGURA = 1320, ALTURA = 900;                        // os mesmos de plugin/Processador.cpp

const { troca, bloco, moldura, fecha } = abre('bateria/index.html', { sequenciador: true });
// gabinete em duas colunas: a peça escolhida à esquerda, transporte e passos à direita
moldura('Bateria eletrônica: 808, 909, 606 e 707', 'Monza Drums', LARGURA, ALTURA, `main.wrap{margin:0;height:100%;display:flex;flex-direction:column;padding:10px 12px 14px}
.machine{margin-bottom:10px}
.cabinet{flex:1;min-height:0;display:grid;grid-template-columns:400px minmax(0,1fr);grid-template-rows:auto auto 1fr}
.cabinet>.head808{grid-column:1/-1;padding:10px 20px}
.cabinet>.voice{grid-row:2/4;grid-column:1;display:block;border-bottom:0;border-right:2px solid var(--line);padding:14px 18px}
.voice .controls{grid-template-columns:1fr 1fr;gap:14px 12px;margin-top:14px}
.voice .ctl{gap:0 9px}.voice .ctl .row{flex-direction:column;gap:0;justify-content:flex-start}
.voice .ctl label{font-size:15px;line-height:1.1;letter-spacing:.02em}
.voice .rk{width:54px;height:54px}
:root[data-machine="707"] .voice .controls{grid-template-columns:1fr;gap:3px}
:root[data-machine="707"] .voice input.kn{height:31px}
:root[data-machine="707"] .voice .ctl .row{flex-direction:row;justify-content:space-between}
.cabinet>.panel{padding:10px 18px}.cabinet>.steps{border-bottom:0}
.seq{overflow:visible;padding:2px}
.grid{grid-template-columns:184px repeat(16,minmax(0,1fr));min-width:0;gap:5px 7px}
.label{background:none}
.step{height:25px}
.pad{height:54px;min-width:0;font-size:18px}
.pad[aria-pressed="false"]{filter:saturate(.35) brightness(.8)}
.tempo{text-align:center;text-transform:uppercase;letter-spacing:.07em;font-weight:600;font-size:16px;margin-left:auto}
.tempo output{display:block;color:var(--accent);font-size:22px}.tempo small{display:block;color:var(--sub);font-size:13px;text-transform:none;letter-spacing:0}
.transport .rk.big{width:64px;height:64px}
.name.toca{filter:brightness(1.35)}
:root[data-machine="606"] .cabinet>.steps{padding-top:22px}
`);
troca('<main>', '<main class="wrap">');
troca('<button class="pad" id="play" type="button">Tocar</button>', '<button class="pad" id="play" type="button" title="Ligados, os passos tocam junto com o Play do Live">Passos ligados</button>');
bloco('        <div class="slider-inline">\n          <label for="bpm">', '        <div class="slider-inline">\n          <label for="swing">', '        <div class="tempo">Tempo<output id="bpm-out">120 bpm</output><small>vem do Live</small></div>\n');

// estado: passos, mute e solo vão no projeto; os controles são parâmetros do plugin
bloco('  var store = {};', '  var machineId = "808";', `  var store = {};
  MACHINE_IDS.forEach(function (mid) { store[mid] = { state: {}, pattern: {}, muted: {}, soloed: {} }; MACHINES[mid].voices.forEach(function (v) { store[mid].state[v.id] = {}; store[mid].pattern[v.id] = []; }); });
  function padroes() {
    MACHINE_IDS.forEach(function (mid) {
      var m = MACHINES[mid], st = store[mid];
      m.voices.forEach(function (v) {
        v.params.forEach(function (p) { st.state[v.id][p.id] = p.val; });
        for (var i = 0; i < 16; i++) st.pattern[v.id][i] = (m.defaults[v.id] || []).indexOf(i) >= 0;
        st.muted[v.id] = st.soloed[v.id] = false;
      });
    });
  }
  padroes();
  function todos() { var o = {}; MACHINE_IDS.forEach(function (mid) { MACHINES[mid].voices.forEach(function (v) { v.params.forEach(function (p) { o["v" + mid + "_" + v.id + "_" + p.id] = store[mid].state[v.id][p.id]; }); }); }); return o; }

`);
// o som é do plugin; as vozes da página ficam só para desenhar a forma de onda
bloco('  // ---------- Destravar o áudio no celular ----------', '  // ---------- Grade ----------', `  var playing = false, run = true, shownStep = -1, saveTimer = null;
  function preview(v) { if (!playing && audible(v)) PONTE.emite({ t: "toca", i: VOICES.indexOf(v) }); }
  var bpmOut = document.getElementById("bpm-out"), swingEl = document.getElementById("swing"), swingOut = document.getElementById("swing-out"), playBtn = document.getElementById("play");
  swingEl.addEventListener("input", function () { swingOut.textContent = swingEl.value + " %"; PONTE.param("swing", Number(swingEl.value)); });
  function showStep(s) {
    if (s === shownStep) return;
    if (shownStep >= 0) cols[shownStep].forEach(function (b) { b.classList.remove("now"); });
    if (s >= 0) cols[s].forEach(function (b) { b.classList.add("now"); });
    shownStep = s;
  }
  function pintaRun() { playBtn.textContent = run ? "Passos ligados" : "Passos desligados"; playBtn.setAttribute("aria-pressed", run ? "true" : "false"); }
  playBtn.addEventListener("click", function () { run = !run; PONTE.param("run", +run); pintaRun(); });
  function textoEstado() {
    var o = {};
    MACHINE_IDS.forEach(function (mid) { var st = store[mid], q = o["m" + mid] = {}; MACHINES[mid].voices.forEach(function (v) { q[v.id] = [st.pattern[v.id].reduce(function (s, x, i) { return s | (x ? 1 << i : 0); }, 0), +!!st.muted[v.id], +!!st.soloed[v.id]]; }); });
    return JSON.stringify(o);
  }
  function saveSoon() { clearTimeout(saveTimer); saveTimer = setTimeout(function () { PONTE.armazem.setItem("bateria:estado", textoEstado()); }, 0); }

`);
troca('muted[v.id] = !muted[v.id]; refreshMS();', 'muted[v.id] = !muted[v.id]; refreshMS(); saveSoon();');
troca('soloed[v.id] = !soloed[v.id]; refreshMS();', 'soloed[v.id] = !soloed[v.id]; refreshMS(); saveSoon();');
troca('  makeEditable(bpmOut, bpmEl, "bpm");\n', '');
troca('        scheduleScope();\n        saveSoon();', '        scheduleScope();\n        PONTE.param("v" + machineId + "_" + v.id + "_" + p.id, state[v.id][p.id]);');
troca('    lastOH = null;\n    if (master) master.gain.value = machine.master;\n', '');
troca('    select(keep || VOICES[0]);\n    saveSoon();', '    select(keep || VOICES[0]);');
troca('if (id !== machineId) setMachine(id);', 'if (id !== machineId) { setMachine(id); PONTE.param("maquina", MACHINE_IDS.indexOf(id)); }');
bloco('  // ---------- Salvamento automático ----------', '  // “Restaurar padrões” pede', '');
bloco('    resetting = true;', '})();\n</script>', `    padroes(); PONTE.difere(todos()); setMachine(machineId); saveSoon();
  });

  function recebeParams(o) {
    var mexeu = false;
    for (var k in o) {
      var m = /^v(\\d+)_(\\w+)_(\\w+)$/.exec(k);
      if (m) { store[m[1]].state[m[2]][m[3]] = Math.round(o[k]); if (m[1] === machineId && m[2] === current.id) { mexeu = true; var q = document.getElementById("p-" + m[3]); if (q) { q.value = o[k]; q.parentNode.querySelector("output").textContent = current.params.find(function (p) { return p.id === m[3]; }).fmt(Math.round(o[k])); } } }
      else if (k === "swing") { swingEl.value = Math.round(o[k]); swingOut.textContent = swingEl.value + " %"; }
      else if (k === "run") { run = o[k] > 0.5; pintaRun(); }
      else if (k === "maquina") { var id = MACHINE_IDS[Math.round(o[k])]; if (id !== machineId) { setMachine(id); mexeu = false; } }
    }
    if (mexeu) scheduleScope();
  }
  setMachine("808"); pintaRun();
  PONTE.escala(${LARGURA}, ${ALTURA});
  PONTE.liga(function (m) {
    if (m.t === "params") recebeParams(m.p);
    else if (m.t === "carrega") {      // janela aberta ou projeto carregado
      var s = null; try { s = JSON.parse(m.estado || "null"); } catch (e) { /* projeto sem batida salva */ }
      padroes(); playing = false;
      MACHINE_IDS.forEach(function (mid) { MACHINES[mid].voices.forEach(function (v) { var l = s && s["m" + mid] && s["m" + mid][v.id]; if (!Array.isArray(l) || l.length !== 3) return; for (var i = 0; i < 16; i++) store[mid].pattern[v.id][i] = !!(l[0] >> i & 1); store[mid].muted[v.id] = !!l[1]; store[mid].soloed[v.id] = !!l[2]; }); });
      recebeParams(m.p); setMachine(machineId); clearTimeout(saveTimer); setTimeout(function () { PONTE.emite({ t: "pronto2" }); }, 0);
    }
    else if (m.t === "tique") {
      [[m.liga, true], [m.desliga, false]].forEach(function (x) { (x[0] || []).forEach(function (n) { if (VOICES[n]) nameBtns[VOICES[n].id].classList.toggle("toca", x[1]); }); });
      if ("bpm" in m) bpmOut.textContent = (Math.round(m.bpm * 10) / 10).toLocaleString("pt-BR") + " bpm";
      if ("toca" in m) { playing = !!m.toca; if (!playing) showStep(-1); }
      if ("passo" in m && playing) showStep(m.passo);
    }
  });
`);
troca('  knobify(document.getElementById("bpm"), true);\n', '');
escreve(fecha(), process.argv[2]);
