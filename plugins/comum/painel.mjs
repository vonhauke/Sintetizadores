// O que todo gera-painel.mjs usa: abre a página web e aplica trocas conferidas, sem alterar a original.
// Cada troca precisa achar o trecho exatamente uma vez; se a página mudar, o build para aqui.
import { readFileSync, writeFileSync, mkdirSync, copyFileSync, readdirSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
const aqui = dirname(fileURLToPath(import.meta.url)), raiz = join(aqui, '..', '..');

export function abre(pagina, { sequenciador = false } = {}) {   // sequenciador: a página fica com o dela
  let h = readFileSync(join(raiz, pagina), 'utf8').replace(/\r\n/g, '\n');
  const troca = (de, para) => { const n = h.split(de).length - 1; if (n !== 1) throw new Error(`gera-painel: esperava 1 ocorrência, achei ${n}: ${de.slice(0, 90)}`); h = h.replace(de, () => para); };
  const bloco = (ini, fim, para) => { const a = h.indexOf(ini), b = h.indexOf(fim, a); if (a < 0 || b < 0 || h.indexOf(ini, a + 1) >= 0) throw new Error('gera-painel: bloco não encontrado: ' + ini.slice(0, 90)); h = h.slice(0, a) + para + h.slice(b); };
  const trecho = (ini, fim) => { const a = h.indexOf(ini), b = h.indexOf(fim, a); if (a < 0 || b < 0) throw new Error('gera-painel: trecho não encontrado: ' + ini.slice(0, 90)); return h.slice(a, b); };
  /* título, fontes, tamanho fixo e a ponte com o plugin */
  const moldura = (tituloAntigo, titulo, largura, altura, css) => {
    troca(`<title>${tituloAntigo}</title>`, `<title>${titulo}</title>`);
    troca('../fonts/fonts.css', 'fonts.css');
    troca('<script src="../voltar.js"></script>', '');
    troca('</head>', `<style>
html,body{overflow:hidden;height:100%}
body{width:${largura}px;height:${altura}px;transform-origin:0 0;user-select:none;-webkit-user-select:none}
.wrap{max-width:none;padding:10px}
.audio-bar,#midi,footer,.acessorios>p{display:none!important}
.acessorios{margin-top:12px;padding:10px 14px}
${css}</style>
<script src="ponte.js"></script>
</head>`);
  };
  /* a janela pequena só encolhe o desenho: as regras para telas estreitas da página não valem aqui */
  /* só ASCII, para os acentos não dependerem da codificação que cada navegador embutido assume */
  const fecha = () => {
    if (!sequenciador && /seq-|pintaSeq|selPasso|seqTocando|st\.seq/.test(h)) throw new Error('gera-painel: sobrou código do sequenciador');
    h = h.replace(/@media \(max-width:\d+px\)/g, '@media (max-width:1px)');
    return h.split(/(<script[\s\S]*?<\/script>)/).map((x, i) => i % 2
      ? x.replace(/[^\x00-\x7f]/g, c => '\\u' + c.charCodeAt(0).toString(16).padStart(4, '0'))
      : x.replace(/[^\x00-\x7f]/gu, c => `&#${c.codePointAt(0)};`)).join('');
  };
  return { troca, bloco, moldura, fecha, trecho };
}
export function escreve(html, saida) {
  mkdirSync(saida, { recursive: true });
  writeFileSync(join(saida, 'index.html'), html);
  copyFileSync(join(aqui, 'ponte.js'), join(saida, 'ponte.js'));
  for (const f of readdirSync(join(raiz, 'fonts'))) if (/\.(css|woff2)$/.test(f)) copyFileSync(join(raiz, 'fonts', f), join(saida, f));
}
