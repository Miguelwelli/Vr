#!/usr/bin/env node
/**
 * agent-status — manda seu progresso para a Arena TV (o painel da TV Box)
 *
 * Exemplos:
 *   node scripts/agent-status.js --status working --task "Criando tela inicial" --step "Editando MainActivity.kt" --progress 60
 *   node scripts/agent-status.js --log "Arquivo criado: app.js" --type file --files 1 --lines-add 120 --tools 1
 *   node scripts/agent-status.js --done --task "Tela inicial pronta"
 *   node scripts/agent-status.js --waiting --step "Preciso que você aprove o layout"
 *
 * Opções: --url (ou env ARENA_TV_URL, padrão http://localhost:8080)
 *         --token (ou env AGENT_TOKEN)
 *         --project "Nome"  (registra/atualiza o projeto no painel)
 *         --progress 0-100  --files N --lines-add N --lines-del N --tools N
 *         --type info|task|file|success|warn|error
 */
'use strict';

function arg(name, fallback) {
  const i = process.argv.indexOf('--' + name);
  if (i >= 0 && process.argv[i + 1] && !process.argv[i + 1].startsWith('--')) return process.argv[i + 1];
  return fallback;
}
const has = (name) => process.argv.includes('--' + name);

async function main() {
  const url = (arg('url', process.env.ARENA_TV_URL || 'http://localhost:8080')).replace(/\/+$/, '');
  const token = arg('token', process.env.AGENT_TOKEN || '');
  const task = arg('task');
  const body = {};

  if (has('done')) { body.status = 'done'; body.taskCompleted = true; body.progress = 100; }
  else if (has('waiting')) body.status = 'waiting';
  else if (has('paused')) body.status = 'paused';
  else if (has('error')) body.status = 'error';
  else if (arg('status')) body.status = arg('status');
  else if (task || arg('step') || arg('progress')) body.status = 'working';

  if (task) body.currentTask = task;
  if (arg('step')) body.currentStep = arg('step');
  if (arg('progress') != null) body.progress = Number(arg('progress'));
  if (arg('log')) { body.log = arg('log'); body.type = arg('type', 'info'); }
  if (arg('files') != null) body.filesChanged = Number(arg('files'));
  if (arg('lines-add') != null) body.linesAdded = Number(arg('lines-add'));
  if (arg('lines-del') != null) body.linesRemoved = Number(arg('lines-del'));
  if (arg('tools') != null) body.toolCalls = Number(arg('tools'));
  if (arg('project')) {
    body.project = {
      name: arg('project'),
      status: body.status || 'working',
      progress: body.progress,
      currentTask: task,
    };
  }

  if (!Object.keys(body).length) {
    console.error('Nada para enviar. Exemplo: node scripts/agent-status.js --status working --task "Minha tarefa" --progress 50');
    process.exit(2);
  }

  const res = await fetch(url + '/api/agent/update', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json', ...(token ? { 'x-agent-token': token } : {}) },
    body: JSON.stringify(body),
  });
  const data = await res.json().catch(() => ({}));
  if (!res.ok) {
    console.error('✖ Servidor recusou (' + res.status + '):', data.error || res.statusText);
    console.error('  O servidor está rodando?  node server/server.js');
    process.exit(1);
  }
  console.log('✔ Arena TV atualizada:', body.currentTask || body.log || body.status || 'heartbeat');
}
main().catch((e) => { console.error('✖ Não consegui falar com o servidor em', process.env.ARENA_TV_URL || 'http://localhost:8080', '-', e.message); process.exit(1); });
