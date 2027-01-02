#!/usr/bin/env node
/**
 * Copia o painel (public/) para dentro do APK (android-tv/.../assets/),
 * para o app abrir direto do arquivo embutido — modo sem PC.
 * Rode depois de mexer no painel:  node scripts/sync-dashboard-assets.js
 */
'use strict';
const fs = require('node:fs');
const path = require('node:path');

const ROOT = path.join(__dirname, '..');
const SRC = path.join(ROOT, 'public');
const DST = path.join(ROOT, 'android-tv', 'app', 'src', 'main', 'assets');
const FILES = ['index.html', 'style.css', 'app.js', 'icon.svg', 'manifest.webmanifest'];

fs.mkdirSync(DST, { recursive: true });
for (const f of FILES) {
  fs.copyFileSync(path.join(SRC, f), path.join(DST, f));
  console.log('✔ assets/' + f);
}
console.log('Painel embutido no APK atualizado.');
