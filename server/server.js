#!/usr/bin/env node
/**
 * Arena TV — Servidor do painel do agente
 *
 * Servidor zero-dependências (só Node >= 18) que:
 *  - serve o painel para TV (pasta ../public)
 *  - mantém o estado "ao vivo" do agente (tarefa atual, progresso, logs, stats)
 *  - transmite atualizações em tempo real via SSE  (GET /api/stream)
 *  - recebe atualizações do agente via POST /api/agent/update
 *
 * Uso:
 *   node server/server.js                     -> http://localhost:8080
 *   node server/server.js --simulate          -> idem + agente simulado (demo)
 *   PORT=3000 AGENT_TOKEN=minha-senha node server/server.js
 *
 * O agente (ou qualquer script/projeto seu) atualiza a TV com:
 *   node scripts/agent-status.js --status working --task "Criando tela inicial" --progress 60
 */
'use strict';

const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');

const PORT = Number(process.env.PORT || 8080);
const HOST = process.env.HOST || '0.0.0.0';
const TOKEN = process.env.AGENT_TOKEN || '';
const SIMULATE = process.argv.includes('--simulate') || process.env.SIMULATE === '1';
const ROOT = path.join(__dirname, '..');
const PUBLIC_DIR = path.join(ROOT, 'public');
const DATA_DIR = path.join(ROOT, 'data');
const STATE_FILE = path.join(DATA_DIR, 'state.json');

const MIME = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.webmanifest': 'application/manifest+json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.ico': 'image/x-icon',
};

const STATUSES = ['working', 'paused', 'waiting', 'done', 'idle', 'error'];

function nowISO() { return new Date().toISOString(); }
function uid() { return crypto.randomBytes(6).toString('hex'); }

function seedState() {
  const t = Date.now();
  const ago = (s) => new Date(t - s * 1000).toISOString();
  return {
    agent: {
      name: 'Arena Agent',
      status: 'working',
      currentTask: 'Criando o aplicativo Arena TV',
      currentStep: 'Montando o servidor em tempo real',
      progress: 35,
      sessionStartedAt: ago(3661), // ~1h de sessão, só para o exemplo ficar bonito
      taskStartedAt: ago(214),
      updatedAt: ago(3),
    },
    stats: {
      tasksCompleted: 12,
      filesChanged: 47,
      linesAdded: 2384,
      linesRemoved: 312,
      toolCalls: 186,
    },
    projects: [
      { id: 'vr', name: 'Vr', status: 'working', progress: 35, currentTask: 'Criando o aplicativo Arena TV', updatedAt: ago(3) },
      { id: 'loja', name: 'Site da Loja', status: 'paused', progress: 70, currentTask: 'Página de produtos (aguardando fotos)', updatedAt: ago(3600 * 5) },
      { id: 'delivery', name: 'App Delivery', status: 'waiting', progress: 20, currentTask: 'Aguardando você aprovar o layout', updatedAt: ago(3600 * 26) },
    ],
    feed: [
      { id: uid(), time: ago(190), type: 'file', message: 'Arquivo criado: server/server.js' },
      { id: uid(), time: ago(120), type: 'task', message: 'Comecei a tarefa "Criando o aplicativo Arena TV"' },
      { id: uid(), time: ago(60), type: 'info', message: 'Analisando repositório Vr (estava vazio — projeto novo)' },
      { id: uid(), time: ago(12), type: 'success', message: 'Estrutura do projeto definida: servidor + painel TV + APK Android' },
    ],
  };
}

function loadState() {
  try {
    const raw = fs.readFileSync(STATE_FILE, 'utf8');
    const s = JSON.parse(raw);
    if (s && s.agent && s.stats && Array.isArray(s.feed) && Array.isArray(s.projects)) return s;
  } catch (_) { /* primeira execução */ }
  return seedState();
}

let state = loadState();
let saveTimer = null;
function saveState() {
  clearTimeout(saveTimer);
  saveTimer = setTimeout(() => {
    try {
      fs.mkdirSync(DATA_DIR, { recursive: true });
      fs.writeFileSync(STATE_FILE, JSON.stringify(state, null, 2));
    } catch (e) { console.error('Falha ao salvar estado:', e.message); }
  }, 300);
}

function publicState() {
  const now = Date.now();
  const sessionSeconds = Math.max(0, Math.floor((now - Date.parse(state.agent.sessionStartedAt)) / 1000));
  return {
    ...state,
    stats: { ...state.stats, sessionSeconds, projectsActive: state.projects.length },
    serverTime: nowISO(),
    uptimeSeconds: Math.floor(process.uptime()),
  };
}

function addFeed(type, message) {
  state.feed.unshift({ id: uid(), time: nowISO(), type: type || 'info', message: String(message).slice(0, 300) });
  if (state.feed.length > 80) state.feed.length = 80;
}

/* ------------------------- SSE (tempo real) ------------------------- */
const clients = new Set();
function broadcast() {
  const payload = 'data: ' + JSON.stringify(publicState()) + '\n\n';
  for (const res of clients) {
    try { res.write(payload); } catch (_) { clients.delete(res); }
  }
}
setInterval(() => { // heartbeat p/ manter a conexão viva atrás de proxies
  for (const res of clients) { try { res.write(': ping\n\n'); } catch (_) { clients.delete(res); } }
}, 15000);

/* ------------------------- Atualizações do agente ------------------------- */
function applyUpdate(body) {
  const a = state.agent;
  const st = state.stats;
  let changed = false;

  if (body.status && STATUSES.includes(body.status)) {
    if (body.status !== a.status) changed = true;
    a.status = body.status;
    if (body.status === 'working' && !body.currentTask) a.taskStartedAt = a.taskStartedAt || nowISO();
  }
  if (typeof body.currentTask === 'string' && body.currentTask.trim()) {
    if (body.currentTask !== a.currentTask) { a.taskStartedAt = nowISO(); a.progress = 0; changed = true; }
    a.currentTask = body.currentTask.trim().slice(0, 200);
  }
  if (typeof body.currentStep === 'string') a.currentStep = body.currentStep.trim().slice(0, 200);
  if (Number.isFinite(body.progress)) a.progress = Math.min(100, Math.max(0, Math.round(body.progress)));
  if (typeof body.agentName === 'string' && body.agentName.trim()) a.name = body.agentName.trim().slice(0, 60);

  const num = (v) => (Number.isFinite(v) ? Math.max(0, Math.floor(v)) : 0);
  st.filesChanged += num(body.filesChanged);
  st.linesAdded += num(body.linesAdded);
  st.linesRemoved += num(body.linesRemoved);
  st.toolCalls += num(body.toolCalls);

  if (body.taskCompleted) {
    st.tasksCompleted += 1;
    a.status = 'done'; a.progress = 100;
    addFeed('success', 'Tarefa concluída: ' + (body.currentTask || a.currentTask));
    changed = true;
  }
  if (typeof body.log === 'string' && body.log.trim()) {
    addFeed(['info', 'task', 'file', 'success', 'warn', 'error'].includes(body.type) ? body.type : 'info', body.log);
    changed = true;
  } else if (changed && body.currentStep) {
    addFeed('task', body.currentStep);
  }

  // Projeto (upsert)
  if (body.project && typeof body.project === 'object' && body.project.name) {
    const p = body.project;
    const wantId = String(p.id || p.name).toLowerCase();
    const wantName = String(p.name).toLowerCase();
    const idx = state.projects.findIndex(
      (x) => String(x.id).toLowerCase() === wantId || String(x.name).toLowerCase() === wantName
    );
    const proj = {
      id: p.id || p.name,
      name: String(p.name).slice(0, 80),
      status: STATUSES.includes(p.status) ? p.status : a.status,
      progress: Number.isFinite(p.progress) ? Math.min(100, Math.max(0, Math.round(p.progress))) : a.progress,
      currentTask: String(p.currentTask || a.currentTask || '').slice(0, 200),
      updatedAt: nowISO(),
    };
    if (idx >= 0) state.projects[idx] = { ...state.projects[idx], ...proj };
    else state.projects.unshift(proj);
  }

  a.updatedAt = nowISO();
  saveState();
  broadcast();
  return publicState();
}

/* ------------------------- Agente simulado (demo) ------------------------- */
let sim = null;
function startSimulator() {
  const tasks = [
    { title: 'Criar servidor em tempo real', steps: ['Analisando o repositório', 'Criando server/server.js', 'Implementando streaming (SSE)', 'Testando os endpoints'] },
    { title: 'Criar painel para a TV', steps: ['Desenhando layout em tela grande', 'Navegação com o controle (D-pad)', 'Relógio e protetor de tela', 'Feed de atividades ao vivo'] },
    { title: 'Criar projeto Android TV', steps: ['Configurando o Gradle', 'MainActivity com WebView', 'Ícone e banner do launcher', 'Workflow de build do APK'] },
    { title: 'Testar e documentar', steps: ['Subindo o servidor', 'Conferindo o painel no navegador', 'Escrevendo o guia de instalação'] },
  ];
  let ti = 0, si = 0, phase = 'working'; // working -> done -> waiting -> próxima
  sim = setInterval(() => {
    const task = tasks[ti % tasks.length];
    if (phase === 'working') {
      const stepName = task.steps[Math.min(si, task.steps.length - 1)];
      const progress = Math.min(100, Math.round(((si + 1) / task.steps.length) * 100 * (0.75 + Math.random() * 0.25)));
      const lines = 8 + Math.floor(Math.random() * 90);
      applyUpdate({
        status: 'working',
        currentTask: task.title,
        currentStep: stepName,
        progress,
        project: { id: 'vr', name: 'Vr', status: 'working', progress, currentTask: task.title },
        log: Math.random() < 0.55 ? null : (si === 0 ? `Comecei a tarefa "${task.title}"` : `${stepName}…`),
        type: 'task',
        filesChanged: Math.random() < 0.4 ? 1 : 0,
        linesAdded: lines,
        linesRemoved: Math.floor(Math.random() * 15),
        toolCalls: 1 + Math.floor(Math.random() * 3),
      });
      si += 1;
      if (si >= task.steps.length) phase = 'done';
    } else if (phase === 'done') {
      applyUpdate({
        status: 'done', progress: 100, taskCompleted: true,
        currentStep: 'Tudo pronto nesta tarefa 🎉',
        project: { id: 'vr', name: 'Vr', status: 'done', progress: 100, currentTask: task.title },
      });
      phase = 'waiting';
    } else {
      applyUpdate({
        status: 'waiting',
        currentStep: 'Aguardando você — tarefas antigas ficam salvas aqui na TV',
        project: { id: 'vr', name: 'Vr', status: 'waiting', progress: 100, currentTask: task.title },
        log: 'Tarefa concluída. Se você fechar esta conversa, o progresso continua visível aqui.',
        type: 'warn',
      });
      ti += 1; si = 0; phase = 'working';
    }
  }, 3500);
  console.log('[simulador] Agente simulado ligado — atualizações a cada 3,5s');
}

/* ------------------------- HTTP ------------------------- */
function sendJSON(res, code, obj) {
  const body = JSON.stringify(obj);
  res.writeHead(code, { 'Content-Type': 'application/json; charset=utf-8', 'Cache-Control': 'no-store' });
  res.end(body);
}
function authorized(req, url) {
  if (!TOKEN) return true;
  return req.headers['x-agent-token'] === TOKEN || url.searchParams.get('token') === TOKEN;
}

const server = http.createServer((req, res) => {
  const url = new URL(req.url, 'http://localhost');
  const p = url.pathname;

  if (p === '/healthz') return sendJSON(res, 200, { ok: true });

  if (p === '/api/status') return sendJSON(res, 200, publicState());

  if (p === '/api/stream') {
    res.writeHead(200, {
      'Content-Type': 'text/event-stream; charset=utf-8',
      'Cache-Control': 'no-cache, no-transform',
      Connection: 'keep-alive',
      'X-Accel-Buffering': 'no',
    });
    res.write('data: ' + JSON.stringify(publicState()) + '\n\n');
    clients.add(res);
    req.on('close', () => clients.delete(res));
    return;
  }

  if (p === '/api/agent/update') {
    if (req.method !== 'POST') return sendJSON(res, 405, { error: 'Use POST' });
    if (!authorized(req, url)) return sendJSON(res, 401, { error: 'Token inválido. Defina AGENT_TOKEN no servidor e passe x-agent-token.' });
    let raw = '';
    req.on('data', (c) => { raw += c; if (raw.length > 1e6) req.destroy(); });
    req.on('end', () => {
      try {
        const body = raw ? JSON.parse(raw) : {};
        return sendJSON(res, 200, { ok: true, state: applyUpdate(body) });
      } catch (e) { return sendJSON(res, 400, { error: 'JSON inválido: ' + e.message }); }
    });
    return;
  }

  if (p === '/api/agent/reset' && req.method === 'POST') {
    if (!authorized(req, url)) return sendJSON(res, 401, { error: 'Token inválido' });
    state = seedState(); saveState(); broadcast();
    return sendJSON(res, 200, { ok: true, state: publicState() });
  }

  // Arquivos estáticos do painel (public/)
  const rel = p === '/' ? 'index.html' : decodeURIComponent(p.slice(1));
  const filePath = path.join(PUBLIC_DIR, rel);
  if (!filePath.startsWith(PUBLIC_DIR)) { res.writeHead(403); return res.end('Forbidden'); }
  fs.readFile(filePath, (err, data) => {
    if (err) { res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' }); return res.end('Não encontrado'); }
    res.writeHead(200, { 'Content-Type': MIME[path.extname(filePath)] || 'application/octet-stream', 'Cache-Control': 'no-cache' });
    res.end(data);
  });
});

server.listen(PORT, HOST, () => {
  console.log(`\n  Arena TV rodando em  http://localhost:${PORT}`);
  console.log(`  Na TV Box / celular na mesma rede Wi-Fi, use o IP deste PC, ex.: http://192.168.0.10:${PORT}`);
  console.log(TOKEN ? '  Token do agente: ATIVADO (header x-agent-token)' : '  Token do agente: desativado (defina AGENT_TOKEN para proteger)');
  if (SIMULATE) startSimulator();
  console.log('');
});
