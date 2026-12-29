/* Arena TV — painel do agente
 * - Recebe o estado em tempo real via SSE (/api/stream) com polling de reserva
 * - Navegação completa pelo controle da TV (setas do D-pad + Enter)
 * - Relógio, protetor de tela e contadores ao vivo
 */
(function () {
  'use strict';

  var $ = function (id) { return document.getElementById(id); };
  var els = {
    livePill: $('livePill'), liveText: $('liveText'), clock: $('clock'), dateLine: $('dateLine'),
    avatar: $('avatar'), agentName: $('agentName'), statusBadge: $('statusBadge'),
    currentTask: $('currentTask'), currentStep: $('currentStep'),
    progressFill: $('progressFill'), progressPct: $('progressPct'),
    taskElapsed: $('taskElapsed'), lastSeen: $('lastSeen'), connMode: $('connMode'),
    stSession: $('stSession'), stTasks: $('stTasks'), stFiles: $('stFiles'),
    stLines: $('stLines'), stTools: $('stTools'), stProjects: $('stProjects'),
    feed: $('feed'), projects: $('projects'),
    screensaver: $('screensaver'), ssClock: $('ssClock'), ssDate: $('ssDate'), ssStatus: $('ssStatus'),
    settingsModal: $('settingsModal'), serverUrlInput: $('serverUrlInput'), currentServerLine: $('currentServerLine'),
  };

  var STATUS_PT = {
    working: '🟢 Trabalhando…', paused: '⏸️ Pausado', waiting: '🙋 Aguardando você',
    done: '✅ Concluído', idle: '💤 Parado', error: '⚠️ Erro',
  };
  var STATUS_EMOJI = { working: '🤖', done: '🎉', waiting: '🙋', paused: '⏸️', idle: '💤', error: '⚠️' };

  var state = null;
  var stateReceivedAt = 0;      // Date.now() local de quando o estado chegou
  var stateSessionSeconds = 0;  // sessionSeconds reportado pelo servidor
  var lastSseAt = 0;
  var pollTimer = null, pollFails = 0, pollDelayTimer = null;
  var es = null;
  var idleTimer = null;
  var IDLE_MS = 180 * 1000; // 3 min sem tocar no controle -> protetor de tela

  function serverBase() {
    var v = '';
    try { v = localStorage.getItem('arenaTvServer') || ''; } catch (e) { /* WebView sem storage */ }
    return v.replace(/\/+$/, '');
  }
  function api(path) { return serverBase() + path; }

  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function fmtNum(n) { return Math.round(Number(n) || 0).toLocaleString('pt-BR'); }
  function pad2(n) { return (n < 10 ? '0' : '') + n; }
  function fmtDuration(totalSec) {
    totalSec = Math.max(0, Math.floor(totalSec));
    var h = Math.floor(totalSec / 3600), m = Math.floor((totalSec % 3600) / 60), s = totalSec % 60;
    return (h > 0 ? h + ':' + pad2(m) : pad2(m)) + ':' + pad2(s);
  }
  function fmtAgo(fromISO) {
    var diff = Math.floor((Date.now() - Date.parse(fromISO)) / 1000);
    if (!isFinite(diff) || diff < 5) return 'agora';
    if (diff < 60) return 'há ' + diff + 's';
    if (diff < 3600) return 'há ' + Math.floor(diff / 60) + 'min';
    return 'há ' + Math.floor(diff / 3600) + 'h' + (Math.floor(diff / 60) % 60 ? Math.floor(diff / 60) % 60 + 'min' : '');
  }
  function fmtTime(iso) {
    var d = new Date(iso);
    return isFinite(d) ? pad2(d.getHours()) + ':' + pad2(d.getMinutes()) + ':' + pad2(d.getSeconds()) : '--:--:--';
  }

  /* ---------------- render ---------------- */
  function render(s) {
    if (!s || !s.agent) return;
    state = s;
    stateReceivedAt = Date.now();
    stateSessionSeconds = s.stats.sessionSeconds || 0;
    var a = s.agent, st = s.stats;

    els.agentName.textContent = a.name || 'Arena Agent';
    els.avatar.textContent = STATUS_EMOJI[a.status] || '🤖';
    els.avatar.classList.toggle('working', a.status === 'working');
    els.statusBadge.textContent = STATUS_PT[a.status] || a.status;
    els.statusBadge.className = 'status-badge ' + (a.status || '');
    els.currentTask.textContent = a.currentTask || '—';
    els.currentStep.textContent = a.currentStep || '';
    var pct = Math.min(100, Math.max(0, Number(a.progress) || 0));
    els.progressFill.style.width = pct + '%';
    els.progressPct.textContent = pct + '%';
    els.stTasks.textContent = fmtNum(st.tasksCompleted);
    els.stFiles.textContent = fmtNum(st.filesChanged);
    els.stLines.textContent = '+' + fmtNum(st.linesAdded) + ' −' + fmtNum(st.linesRemoved);
    els.stTools.textContent = fmtNum(st.toolCalls);
    els.stProjects.textContent = fmtNum(st.projectsActive != null ? st.projectsActive : (s.projects || []).length);

    els.feed.innerHTML = (s.feed || []).slice(0, 10).map(function (f) {
      return '<li><span class="dot ' + esc(f.type || 'info') + '"></span>' +
        '<span class="msg">' + esc(f.message) + '</span><time>' + fmtTime(f.time) + '</time></li>';
    }).join('') || '<li><span class="msg">Nenhuma atividade ainda…</span></li>';

    els.projects.innerHTML = (s.projects || []).map(function (p) {
      var pr = Math.min(100, Math.max(0, Number(p.progress) || 0));
      return '<div class="project">' +
        '<span class="p-icon">📁</span>' +
        '<div><div class="p-name">' + esc(p.name) + '</div><div class="p-task">' + esc(p.currentTask || '') + '</div></div>' +
        '<span class="p-status ' + esc(p.status || '') + '">' + esc(STATUS_PT[p.status] || p.status || '') + ' · <span class="p-pct">' + pr + '%</span></span>' +
        '<div class="p-bar"><div style="width:' + pr + '%"></div></div></div>';
    }).join('') || '<div class="p-task">Nenhum projeto registrado ainda.</div>';

    tickTimers();
  }

  function setConn(mode, text) {
    els.livePill.className = 'live-pill' + (mode === 'off' ? ' off' : mode === 'poll' ? ' poll' : '');
    els.liveText.textContent = text;
    els.connMode.textContent = mode === 'live' ? 'tempo real (SSE)' : mode === 'poll' ? 'atualizando a cada 6s' : 'sem conexão — tentando…';
  }

  /* ---------------- conexão: SSE + polling ---------------- */
  function pollOnce(force) {
    fetch(api('/api/status'), { cache: 'no-store' })
      .then(function (r) { if (!r.ok) throw new Error(r.status); return r.json(); })
      .then(function (s) {
        pollFails = 0;
        if (Date.now() - lastSseAt > 12000 || force) {
          if (Date.now() - lastSseAt <= 12000 && !force) return;
          render(s);
          if (!es || es.readyState !== 1) setConn('poll', 'atualizando…');
          else setConn('live', 'AO VIVO');
        }
      })
      .catch(function () {
        pollFails++;
        setConn('off', 'servidor offline — tentando de novo');
      });
  }
  function schedulePoll() {
    clearTimeout(pollDelayTimer);
    pollDelayTimer = setTimeout(function () { pollOnce(false); schedulePoll(); }, 6000);
  }
  function connectSSE() {
    if (es) { try { es.close(); } catch (e) {} es = null; }
    if (typeof EventSource === 'undefined') { setConn('poll', 'atualizando…'); return; }
    try {
      es = new EventSource(api('/api/stream'));
    } catch (e) { setConn('poll', 'atualizando…'); return; }
    es.onopen = function () { lastSseAt = Date.now(); setConn('live', 'AO VIVO'); };
    es.onmessage = function (ev) {
      lastSseAt = Date.now();
      try { render(JSON.parse(ev.data)); setConn('live', 'AO VIVO'); } catch (e) { /* heartbeat etc. */ }
    };
    es.onerror = function () { setConn('poll', 'reconectando ao vivo…'); /* o navegador tenta de novo sozinho; o polling cobre o intervalo */ };
  }
  function reconnectAll() {
    lastSseAt = 0;
    connectSSE();
    pollOnce(true);
    updateCurrentServerLine();
  }

  /* ---------------- relógio / timers locais ---------------- */
  function tickTimers() {
    if (!state) return;
    var a = state.agent;
    els.stSession.textContent = fmtDuration(stateSessionSeconds + (Date.now() - stateReceivedAt) / 1000);
    var t0 = Date.parse(a.taskStartedAt || a.updatedAt);
    els.taskElapsed.textContent = isFinite(t0) ? fmtDuration((Date.now() - t0) / 1000) : '—';
    els.lastSeen.textContent = a.updatedAt ? fmtAgo(a.updatedAt) : '—';
  }
  function tickClock() {
    var d = new Date();
    var time = pad2(d.getHours()) + ':' + pad2(d.getMinutes()) + ':' + pad2(d.getSeconds());
    els.clock.textContent = time;
    var dateStr = d.toLocaleDateString('pt-BR', { weekday: 'long', day: 'numeric', month: 'long' });
    els.dateLine.textContent = dateStr;
    if (!els.screensaver.hidden) {
      els.ssClock.textContent = pad2(d.getHours()) + ':' + pad2(d.getMinutes());
      els.ssDate.textContent = dateStr;
      if (state) {
        els.ssStatus.textContent = (STATUS_PT[state.agent.status] || '') + ' — ' + (state.agent.currentTask || '');
      }
    }
    tickTimers();
  }
  setInterval(tickClock, 1000);

  /* ---------------- protetor de tela ---------------- */
  function showScreensaver() { els.screensaver.hidden = false; tickClock(); }
  function hideScreensaver() { els.screensaver.hidden = true; resetIdle(); }
  function resetIdle() {
    clearTimeout(idleTimer);
    if (els.screensaver.hidden && els.settingsModal.hidden) {
      idleTimer = setTimeout(showScreensaver, IDLE_MS);
    }
  }

  /* ---------------- D-pad: navegação espacial ---------------- */
  function focusables() {
    var scope = els.settingsModal.hidden ? document : els.settingsModal;
    return Array.prototype.slice.call(scope.querySelectorAll('[data-focusable]'))
      .filter(function (el) { return el.offsetParent !== null || el === document.activeElement; });
  }
  var currentFocus = null;
  function setFocus(el) {
    if (currentFocus) currentFocus.classList.remove('focused');
    currentFocus = el;
    if (el) {
      el.classList.add('focused');
      if (el.tagName === 'INPUT') el.focus();
      else if (document.activeElement && document.activeElement.blur) document.activeElement.blur();
    }
  }
  function moveFocus(dir) {
    var list = focusables();
    if (!list.length) return;
    if (!currentFocus || list.indexOf(currentFocus) < 0) { setFocus(list[0]); return; }
    var r = currentFocus.getBoundingClientRect();
    var cx = r.left + r.width / 2, cy = r.top + r.height / 2;
    var best = null, bestScore = Infinity;
    list.forEach(function (el) {
      if (el === currentFocus) return;
      var b = el.getBoundingClientRect();
      var dx = (b.left + b.width / 2) - cx, dy = (b.top + b.height / 2) - cy;
      var inDir = (dir === 'left' && dx < -4) || (dir === 'right' && dx > 4) ||
                  (dir === 'up' && dy < -4) || (dir === 'down' && dy > 4);
      if (!inDir) return;
      var primary = (dir === 'left' || dir === 'right') ? Math.abs(dx) : Math.abs(dy);
      var cross = (dir === 'left' || dir === 'right') ? Math.abs(dy) : Math.abs(dx);
      var score = primary + cross * 2.5;
      if (score < bestScore) { bestScore = score; best = el; }
    });
    if (best) setFocus(best);
  }

  /* ---------------- configurações ---------------- */
  function updateCurrentServerLine() {
    var base = serverBase();
    els.currentServerLine.textContent = base
      ? 'Servidor atual: ' + base
      : 'Servidor atual: mesmo endereço desta página (' + location.origin + ')';
  }
  function openSettings() {
    els.serverUrlInput.value = serverBase();
    els.settingsModal.hidden = false;
    updateCurrentServerLine();
    setFocus(els.serverUrlInput);
    setTimeout(function () { try { els.serverUrlInput.select(); } catch (e) {} }, 50);
  }
  function closeSettings() {
    els.settingsModal.hidden = true;
    setFocus($('btnSettings'));
    resetIdle();
  }
  $('btnSettings').addEventListener('click', openSettings);
  $('btnCloseSettings').addEventListener('click', closeSettings);
  $('btnSaveServer').addEventListener('click', function () {
    var v = els.serverUrlInput.value.trim().replace(/\/+$/, '');
    if (v && !/^https?:\/\//i.test(v)) v = 'http://' + v;
    try {
      if (v) localStorage.setItem('arenaTvServer', v);
      else localStorage.removeItem('arenaTvServer');
    } catch (e) { /* sem storage: só vale nesta sessão */ }
    closeSettings();
    reconnectAll();
  });
  els.settingsModal.addEventListener('click', function (ev) { if (ev.target === els.settingsModal) closeSettings(); });

  /* ---------------- teclado / controle remoto ---------------- */
  document.addEventListener('keydown', function (ev) {
    var key = ev.key;
    resetIdle();

    if (!els.screensaver.hidden) { hideScreensaver(); ev.preventDefault(); return; }

    var arrows = { ArrowLeft: 'left', ArrowRight: 'right', ArrowUp: 'up', ArrowDown: 'down' };
    if (arrows[key]) { ev.preventDefault(); moveFocus(arrows[key]); return; }

    if (key === 'Escape' || key === 'GoBack' || key === 'BrowserBack') {
      if (!els.settingsModal.hidden) { closeSettings(); ev.preventDefault(); }
      return;
    }
    if (key === 'Enter' || key === ' ') {
      var el = currentFocus;
      if (el && el.tagName === 'INPUT') return; // dentro do campo, Enter não fecha
      if (el && el.click) { ev.preventDefault(); el.click(); }
      return;
    }
    var k = (key || '').toLowerCase();
    if (k === 's') { showScreensaver(); }
    else if (k === 'c') { els.settingsModal.hidden ? openSettings() : closeSettings(); }
    else if (k === 'r') { pollOnce(true); }
  });
  ['mousemove', 'touchstart', 'click'].forEach(function (name) {
    document.addEventListener(name, function () { resetIdle(); }, { passive: true });
  });
  document.addEventListener('click', function (ev) {
    var t = ev.target.closest ? ev.target.closest('[data-focusable]') : null;
    if (t) setFocus(t);
  });

  /* ---------------- início ---------------- */
  setFocus($('btnSettings'));
  tickClock();
  reconnectAll();
  schedulePoll();
  resetIdle();
  window.__arenaTV = { refresh: function () { pollOnce(true); }, reconnect: reconnectAll, getState: function () { return state; } };
})();
