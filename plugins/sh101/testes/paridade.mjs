// Uso: node paridade.mjs <caminho do render>
import { compara } from '../../comum/testes/espectro.mjs';
import { cenarios } from './cenarios.mjs';
await compara({ exe: process.argv[2], cenarios, referencia: new URL('./referencia.json', import.meta.url) });
