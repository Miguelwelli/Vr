#!/usr/bin/env node
/**
 * Simulador avulso: manda atualizações fake para um servidor Arena TV já rodando.
 * Útil para testar a TV sem o agente de verdade.
 *
 *   node scripts/simulate.js [--url http://192.168.0.10:8080] [--interval 3500]
 *
 * (O servidor também tem modo simulado próprio:  node server/server.js --simulate)
 */
'use strict';

const urlIdx = process.argv.indexOf('--url');
const URL_BASE = (urlIdx >= 0 ? process.argv[urlIdx + 1] : process.env.ARENA_TV_URL || 'http://localhost:8080').replace(/\/+$/, '');
const intIdx = process.argv.indexOf('--interval');
const INTERVAL = intIdx >= 0 ? Number(process.argv[intIdx + 1]) : 3500;
const TOKEN = process.env.AGENT_TOKEN || '';

const TASKS = [
  { title: 'Criar servidor em tempo real', steps: ['Analisando o repositório', 'Criando server/server.js', 'Streaming ao vivo (SSE)', 'Testando endpoints'] },
  { title: 'Criar painel para a TV', steps: ['Layout em tela grande', 'Navegação pelo controle', 'Protetor de tela', 'Feed ao vivo'] },
  { title: 'Criar projeto Android TV', steps: ['Configurando Gradle', 'MainActivity/WebView', 'Ícone e banner', 'Build do APK no GitHub'] },
  { title: 'Testar e documentar', steps: ['Subindo o servidor', 'Conferindo no navegador', 'Guia de instalação'] },
];

let ti = 0, si = 0, phase = 'working';

async function post(body) {
  const res = await fetch(URL_BASE + '/api/agent/update', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json', ...(TOKEN ? { 'x-agent-token': TOKEN } : {}) },
    body: JSON.stringify(body),
  });
  if (!res.ok) throw new Error('HTTP ' + res.status);
}

async function tick() {
  const task = TASKS[ti % TASKS.length];
  try {
    if (phase === 'working') {
      const progress = Math.min(100, Math.round(((si + 1) / task.steps.length) * 90) + Math.floor(Math.random() * 8));
      await post({
        status: 'working', currentTask: task.title,
        currentStep: task.steps[Math.min(si, task.steps.length - 1)], progress,
        project: { id: 'vr', name: 'Vr', status: 'working', progress, currentTask: task.title },
        log: si === 0 ? `Comecei a tarefa "${task.title}"` : null, type: 'task',
        filesChanged: Math.random() < 0.4 ? 1 : 0,
        linesAdded: 10 + Math.floor(Math.random() * 80),
        linesRemoved: Math.floor(Math.random() * 12),
        toolCalls: 1 + Math.floor(Math.random() * 3),
      });
      si++; if (si >= task.steps.length) phase = 'done';
    } else if (phase === 'done') {
      await post({
        status: 'done', progress: 100, taskCompleted: true, currentTask: task.title,
        currentStep: 'Tudo pronto nesta tarefa 🎉',
        project: { id: 'vr', name: 'Vr', status: 'done', progress: 100, currentTask: task.title },
      });
      phase = 'waiting';
    } else {
      await post({
        status: 'waiting', currentTask: task.title,
        currentStep: 'Aguardando você — o progresso continua salvo na TV',
        project: { id: 'vr', name: 'Vr', status: 'waiting', progress: 100, currentTask: task.title },
      });
      ti++; si = 0; phase = 'working';
    }
  } catch (e) {
    console.error('✖', e.message, '— o servidor está rodando em', URL_BASE, '?');
  }
}

console.log('Simulando agente para', URL_BASE, 'a cada', INTERVAL, 'ms (Ctrl+C para parar)');
tick();
setInterval(tick, INTERVAL);
