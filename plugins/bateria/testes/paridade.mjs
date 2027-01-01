// Uso: node paridade.mjs <caminho do render>
import { readFileSync } from 'node:fs';
import { compara } from '../../comum/testes/espectro.mjs';
import { cenarios } from './cenarios.mjs';
import { arquivo, tabela } from './tabela.mjs';
if (readFileSync(arquivo, 'utf8').replace(/\r\n/g, '\n') !== tabela()) { console.error('motor/Tabela.h não corresponde à página: rode node testes/tabela.mjs'); process.exit(1); }
await compara({ exe: process.argv[2], cenarios, referencia: new URL('./referencia.json', import.meta.url) });
