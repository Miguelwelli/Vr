#!/usr/bin/env node
/**
 * Verificação de sintaxe dos arquivos Java com um parser Java (Chevrotain).
 *
 * Não substitui o `javac`: erro de tipo não aparece aqui. Serve para pegar
 * chave faltando, parêntese sobrando e vírgula errada antes de abrir o SDK.
 *
 * Uso:
 *   npm --prefix tools/check install
 *   node tools/check/parse.mjs
 */
import { readFileSync, readdirSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const folder = resolve(here, '../../app/src/main/java/br/lume/tv');
const extra = ['tools/NowControlsTest.java', 'tools/ControlDeckTest.java'].map((p) =>
  resolve(here, '../..', p));

let parse;
try {
  ({ parse } = await import('java-parser'));
} catch (error) {
  console.error('Falta a dependência. Rode: npm --prefix tools/check install');
  process.exit(2);
}

const files = readdirSync(folder)
  .filter((name) => name.endsWith('.java'))
  .map((name) => join(folder, name))
  .concat(extra.filter((file) => {
    try {
      readFileSync(file);
      return true;
    } catch (error) {
      return false;
    }
  }));

let failures = 0;
for (const file of files) {
  const text = readFileSync(file, 'utf8');
  const name = file.split('/').pop();
  try {
    parse(text);
    console.log('OK    ' + name);
  } catch (error) {
    failures += 1;
    const lines = String(error.message).split('\n').slice(0, 6).join('\n      ');
    console.log('FALHA ' + name + '\n      ' + lines);
  }
}

console.log(`\n${files.length - failures}/${files.length} arquivos sem erro de sintaxe`);
process.exit(failures ? 1 : 0);
