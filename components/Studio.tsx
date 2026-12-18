"use client";

import { useEffect, useMemo, useRef, useState } from "react";
import {
  AlertCircle,
  ArrowRight,
  BarChart3,
  Bell,
  CalendarDays,
  Check,
  CheckCircle2,
  ChevronDown,
  ChevronRight,
  CircleHelp,
  Clock3,
  Download,
  FileVideo,
  FolderOpen,
  Link2,
  Library,
  Loader2,
  Moon,
  MoreHorizontal,
  Play,
  Plus,
  RefreshCw,
  Search,
  Settings,
  SlidersHorizontal,
  Sparkles,
  Sun,
  UploadCloud,
  WandSparkles,
  X,
  Youtube,
  Zap,
} from "lucide-react";
import {
  DEFAULT_SETTINGS,
  DURATION_LABELS,
  type ClipPlan,
  type ClipSettings,
  type CreateMode,
  type RenderedClip,
  type VideoAnalysis,
} from "@/lib/types";
import { clamp, formatTime, normalizeYouTubeUrl } from "@/lib/clips";
import { LogoMark, ModeArtwork, VideoArtwork } from "./Artwork";
import SettingsPanel, { type SettingsTab } from "./SettingsPanel";

type View = "create" | "library" | "calendar" | "analytics";
type Phase = "idle" | "analyzing" | "review" | "rendering" | "done" | "error";

const navItems: { id: View; label: string; icon: typeof Sparkles }[] = [
  { id: "create", label: "Criar", icon: Sparkles },
  { id: "library", label: "Biblioteca", icon: Library },
  { id: "calendar", label: "Calendário", icon: CalendarDays },
  { id: "analytics", label: "Análises", icon: BarChart3 },
];

const modes: { id: CreateMode; title: string; description: string }[] = [
  { id: "highlights", title: "Destaques", description: "Os melhores momentos, cada um por si" },
  { id: "series", title: "Série", description: "Partes em sequência que contam a história inteira" },
  { id: "full", title: "Toda a história", description: "O vídeo dividido em capítulos para acompanhar" },
];

function ClipCard({ clip, index, analysis, onOpen }: { clip: RenderedClip; index: number; analysis: VideoAnalysis; onOpen: (clip: RenderedClip) => void }) {
  return (
    <article className="clip-card">
      <button className="clip-preview" onClick={() => onOpen(clip)} aria-label={`Abrir prévia do clipe ${index + 1}`}>
        <VideoArtwork thumbnail={analysis.thumbnail} title={clip.title} />
        <span className="clip-number">0{index + 1}</span>
        <span className="clip-duration"><Clock3 size={12} />{formatTime(clip.duration)}</span>
        <span className="score-badge">{clip.score}% <small>score</small></span>
      </button>
      <div className="clip-card-body">
        <span className="card-kicker">CLIPE {String(index + 1).padStart(2, "0")}</span>
        <h3>{clip.title}</h3>
        <p>{formatTime(clip.start)} — {formatTime(clip.end)} <span>·</span> {clip.reason}</p>
        <div className="clip-card-actions">
          <button className="text-button" onClick={() => onOpen(clip)}><Play size={15} />Prévia</button>
          <a className="text-button" href={clip.downloadUrl || clip.videoUrl} download><Download size={15} />Baixar</a>
        </div>
      </div>
    </article>
  );
}

function PlanCard({
  clip,
  index,
  totalDuration,
  onChange,
  onRemove,
}: {
  clip: ClipPlan;
  index: number;
  totalDuration: number;
  onChange: (patch: Partial<ClipPlan>) => void;
  onRemove: () => void;
}) {
  const maxStart = Math.max(0, totalDuration - 0.5);
  const maxDuration = Math.max(0.5, totalDuration - clip.start);
  return (
    <article className="plan-card">
      <div className="plan-card-top"><span className="plan-index">0{index + 1}</span><span className="plan-score"><Zap size={13} />{clip.score}%</span></div>
      <h3>{clip.title}</h3>
      <p>{clip.caption ? `“${clip.caption}”` : clip.reason}</p>
      <div className="plan-edit-controls">
        <label>
          <span>Início (s)</span>
          <input
            aria-label={`Início do clipe ${index + 1}`}
            type="number"
            min={0}
            max={maxStart}
            step={0.5}
            value={clip.start}
            onChange={(event) => onChange({ start: event.target.valueAsNumber })}
          />
        </label>
        <label>
          <span>Duração (s)</span>
          <input
            aria-label={`Duração do clipe ${index + 1}`}
            type="number"
            min={0.5}
            max={maxDuration}
            step={0.5}
            value={clip.duration}
            onChange={(event) => onChange({ duration: event.target.valueAsNumber })}
          />
        </label>
      </div>
      <div className="plan-card-footer">
        <span><Clock3 size={13} />{formatTime(clip.start)} — {formatTime(clip.end)}</span>
        <button type="button" onClick={onRemove} aria-label={`Remover clipe ${index + 1}`}><X size={13} />Remover</button>
      </div>
    </article>
  );
}

function ProcessingState({ phase, progress }: { phase: "analyzing" | "rendering"; progress: number }) {
  const rendering = phase === "rendering";
  const steps = rendering ? ["Vídeo recebido", "Aplicando edição", "Gerando arquivos MP4"] : ["Link recebido", "Lendo transcrição", "Calculando os melhores momentos"];
  return (
    <section className="panel processing-panel">
      <div className="processing-visual"><div className="wave-form">{Array.from({ length: 28 }).map((_, index) => <i key={index} style={{ height: `${12 + ((index * 13) % 42)}px`, animationDelay: `${index * 45}ms` }} />)}</div><span className="processing-orbit"><Sparkles size={24} /></span></div>
      <div className="processing-copy"><span className="eyebrow">{rendering ? " Renderizando seu projeto" : "Analisando seu vídeo"}</span><h2>{rendering ? "Dando o toque final nos clipes" : "Procurando os momentos que prendem"}</h2><p>{rendering ? "Isso pode levar alguns minutos. Você pode acompanhar o progresso por aqui." : "Estamos lendo o conteúdo e avaliando gancho, ritmo e contexto."}</p><div className="progress-track"><span style={{ width: `${progress}%` }} /></div><div className="progress-meta"><span>{progress}% concluído</span><span>{rendering ? "Renderização" : "Seleção inteligente"}</span></div></div>
      <div className="processing-steps">{steps.map((step, index) => <div key={step} className={index < Math.floor(progress / 34) ? "complete" : index === Math.floor(progress / 34) ? "current" : ""}><span>{index < Math.floor(progress / 34) ? <Check size={14} /> : index + 1}</span><p>{step}</p></div>)}</div>
    </section>
  );
}

function EmptyLibrary({ onCreate }: { onCreate: () => void }) {
  return <div className="empty-state large-empty"><span className="empty-icon"><FolderOpen size={28} /></span><h2>Sua biblioteca está esperando</h2><p>Crie seu primeiro clipe e ele aparece aqui, pronto para revisitar e baixar.</p><button className="primary-button" onClick={onCreate}><Plus size={17} />Criar meu primeiro clipe</button></div>;
}

function CalendarView({ onCreate }: { onCreate: () => void }) {
  const now = new Date();
  const month = now.toLocaleDateString("pt-BR", { month: "long", year: "numeric" });
  const days = Array.from({ length: 35 }, (_, index) => index - now.getDay() + 1);
  return (
    <div className="secondary-page">
      <div className="page-heading compact"><div><span className="eyebrow">PLANEJAMENTO</span><h1>Calendário de conteúdo</h1><p>Organize suas publicações sem sair do estúdio.</p></div><button className="primary-button" onClick={onCreate}><Plus size={17} />Novo clipe</button></div>
      <div className="calendar-layout"><section className="panel calendar-panel"><div className="panel-heading"><div><h2>{month.charAt(0).toUpperCase() + month.slice(1)}</h2><p>Sua grade de publicação</p></div><span className="soft-badge">Em planejamento</span></div><div className="weekdays">{["Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb"].map((day) => <span key={day}>{day}</span>)}</div><div className="calendar-days">{days.map((day, index) => <span key={`${day}-${index}`} className={day === now.getDate() ? "today" : ""}>{day > 0 && day <= 31 ? day : ""}</span>)}</div></section><aside className="panel integration-panel"><span className="section-icon"><CalendarDays size={20} /></span><h2>Publicação automática</h2><p>Em breve você conecta suas contas e agenda os clipes direto do calendário.</p><div className="integration-row"><span className="integration-icon whatsapp"><MessageIcon /></span><div><strong>WhatsApp</strong><small>Envio de clipes e notificações</small></div><span className="soon-badge">EM BREVE</span></div><div className="integration-row"><span className="integration-icon youtube"><Youtube size={19} /></span><div><strong>YouTube</strong><small>Shorts e vídeos longos</small></div><span className="soon-badge">EM BREVE</span></div><button className="text-button" onClick={onCreate}>Criar um clipe agora <ArrowRight size={15} /></button></aside></div>
    </div>
  );
}

function MessageIcon() {
  return <svg viewBox="0 0 24 24" width="19" height="19" fill="none" aria-hidden="true"><path d="M20 11.5a8 8 0 0 1-11.7 7.1L4 20l1.4-4.1A8 8 0 1 1 20 11.5Z" stroke="currentColor" strokeWidth="1.8" strokeLinejoin="round" /><path d="M8 10h8M8 14h5" stroke="currentColor" strokeWidth="1.8" strokeLinecap="round" /></svg>;
}

function AnalyticsView({ clips }: { clips: RenderedClip[] }) {
  return (
    <div className="secondary-page">
      <div className="page-heading compact"><div><span className="eyebrow">DESEMPENHO</span><h1>Análises</h1><p>Entenda o que funciona com o seu público.</p></div><span className="soft-badge"><span className="status-dot" />Dados ao vivo em breve</span></div>
      <div className="metric-grid"><div className="panel metric-card"><span>Clipes criados</span><strong>{clips.length}</strong><small>Neste protótipo</small></div><div className="panel metric-card"><span>Visualizações</span><strong>—</strong><small>Conecte uma plataforma</small></div><div className="panel metric-card"><span>Taxa de retenção</span><strong>—</strong><small>Disponível após publicação</small></div></div>
      <section className="panel analytics-empty"><div className="analytics-chart">{[32, 48, 40, 66, 54, 78, 62, 88, 70, 94, 82, 100].map((height, index) => <i key={index} style={{ height: `${height}%` }} />)}</div><div><span className="empty-icon"><BarChart3 size={25} /></span><h2>Seu próximo clipe começa uma história</h2><p>Quando a publicação estiver disponível, aqui você vai acompanhar visualizações, curtidas, comentários e retenção.</p></div></section>
    </div>
  );
}

export default function Studio() {
  const [settings, setSettings] = useState<ClipSettings>(DEFAULT_SETTINGS);
  const [settingsLoaded, setSettingsLoaded] = useState(false);
  const [settingsOpen, setSettingsOpen] = useState(false);
  const [settingsTab, setSettingsTab] = useState<SettingsTab>("duration");
  const [view, setView] = useState<View>("create");
  const [url, setUrl] = useState("");
  const [file, setFile] = useState<File | null>(null);
  const [uploadId, setUploadId] = useState<string | null>(null);
  const [phase, setPhase] = useState<Phase>("idle");
  const [progress, setProgress] = useState(0);
  const [analysis, setAnalysis] = useState<VideoAnalysis | null>(null);
  const [analysisSettings, setAnalysisSettings] = useState("");
  const [rendered, setRendered] = useState<RenderedClip[]>([]);
  const [demoMode, setDemoMode] = useState(false);
  const [error, setError] = useState("");
  const [toast, setToast] = useState("");
  const [dark, setDark] = useState(false);
  const [searchOpen, setSearchOpen] = useState(false);
  const [searchQuery, setSearchQuery] = useState("");
  const [selectedClip, setSelectedClip] = useState<RenderedClip | null>(null);
  const toastTimer = useRef<number | null>(null);
  const fileInput = useRef<HTMLInputElement>(null);

  useEffect(() => {
    try {
      const saved = localStorage.getItem("vr-clip-settings");
      if (saved) setSettings({ ...DEFAULT_SETTINGS, ...JSON.parse(saved) });
      setDark(localStorage.getItem("vr-clip-theme") === "dark");
    } catch { /* Storage can be disabled in private browsing. */ }
    setSettingsLoaded(true);
  }, []);

  useEffect(() => {
    if (!settingsLoaded) return;
    try { localStorage.setItem("vr-clip-settings", JSON.stringify(settings)); } catch { /* no-op */ }
  }, [settings, settingsLoaded]);

  useEffect(() => {
    document.documentElement.dataset.theme = dark ? "dark" : "light";
    try { localStorage.setItem("vr-clip-theme", dark ? "dark" : "light"); } catch { /* no-op */ }
  }, [dark]);

  useEffect(() => {
    if (phase !== "analyzing" && phase !== "rendering") return;
    const interval = window.setInterval(() => setProgress((current) => current >= 88 ? current : current + Math.max(1, Math.ceil((88 - current) / 10))), 650);
    return () => window.clearInterval(interval);
  }, [phase]);

  useEffect(() => () => { if (toastTimer.current) window.clearTimeout(toastTimer.current); }, []);

  const notify = (message: string) => {
    setToast(message);
    if (toastTimer.current) window.clearTimeout(toastTimer.current);
    toastTimer.current = window.setTimeout(() => setToast(""), 4200);
  };

  const updateSettings = (patch: Partial<ClipSettings>) => setSettings((current) => ({ ...current, ...patch }));
  function updateUrl(value: string) {
    setUrl(value);
    setFile(null);
    setUploadId(null);
    setAnalysis(null);
    setRendered([]);
    setPhase("idle");
    setProgress(0);
    setDemoMode(false);
    setError("");
    if (fileInput.current) fileInput.current.value = "";
  }
  const openSettings = (tab: SettingsTab = "duration") => { setSettingsTab(tab); setSettingsOpen(true); };
  const settingsChanged = Boolean(analysis && analysisSettings !== JSON.stringify(settings));
  const filteredClips = useMemo(() => rendered.filter((clip) => `${clip.title} ${clip.reason}`.toLowerCase().includes(searchQuery.toLowerCase())), [rendered, searchQuery]);

  async function runAnalysis(demo = false) {
    const normalizedUrl = normalizeYouTubeUrl(url);
    if (!demo && !file && !normalizedUrl) {
      setError("Cole um link válido do YouTube ou selecione um vídeo para começar.");
      setPhase(analysis ? "review" : "idle");
      return;
    }
    setError("");
    setDemoMode(demo);
    setUploadId(null);
    setAnalysis(null);
    setRendered([]);
    setProgress(12);
    setPhase("analyzing");
    try {
      let response: Response;
      if (file && !demo) {
        const form = new FormData();
        form.append("file", file);
        form.append("settings", JSON.stringify(settings));
        response = await fetch("/api/upload/analyze", { method: "POST", body: form });
      } else {
        response = await fetch("/api/analyze", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ url: demo ? "demo" : normalizedUrl || url, demo, settings }),
        });
      }
      const payload = await response.json();
      if (!response.ok) throw new Error(payload.error || "Não foi possível analisar o vídeo.");
      setAnalysis(payload.analysis);
      setUploadId(payload.uploadId || null);
      setAnalysisSettings(JSON.stringify(settings));
      setProgress(100);
      setPhase("review");
      notify(payload.analysis.selectionMethod === "demo" ? "Demonstração pronta para revisar." : "Seleção de clipes pronta para revisão.");
    } catch (caught) {
      setError(caught instanceof Error ? caught.message : "Não foi possível analisar o vídeo.");
      setPhase(analysis ? "review" : "idle");
    }
  }

  async function renderClips() {
    if (!analysis) return;
    if (!analysis.clips.length) {
      setError("Adicione pelo menos um clipe antes de gerar.");
      return;
    }
    if (settingsChanged) {
      setError("As configurações mudaram. Analise o vídeo novamente para atualizar a seleção.");
      setPhase("review");
      return;
    }
    setError("");
    setProgress(18);
    setPhase("rendering");
    try {
      let response: Response;
      if (file && !demoMode) {
        const form = new FormData();
        form.append("file", file);
        form.append("analysis", JSON.stringify(analysis));
        form.append("settings", JSON.stringify(settings));
        response = await fetch("/api/clips", { method: "POST", body: form });
      } else {
        response = await fetch("/api/clips", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ url: demoMode ? "demo" : uploadId ? "" : url, demo: demoMode, analysis, settings, uploadId: uploadId || undefined }),
        });
      }
      const payload = await response.json();
      if (!response.ok) throw new Error(payload.error || "Não foi possível gerar os clipes.");
      setAnalysis(payload.analysis);
      setRendered(payload.clips);
      setProgress(100);
      setPhase("done");
      notify(`${payload.clips.length} clipes prontos para revisar e baixar.`);
    } catch (caught) {
      setError(caught instanceof Error ? caught.message : "Não foi possível gerar os clipes.");
      setPhase("review");
    }
  }

  function resetProject() {
    setUrl(""); setFile(null); setUploadId(null); setAnalysis(null); setRendered([]); setPhase("idle"); setError(""); setProgress(0); setDemoMode(false);
    if (fileInput.current) fileInput.current.value = "";
  }

  function updatePlanClip(index: number, patch: Partial<ClipPlan>) {
    setAnalysis((current) => {
      if (!current) return current;
      const clips = current.clips.map((clip, clipIndex) => {
        if (clipIndex !== index) return clip;
        const requestedStart = patch.start === undefined ? clip.start : patch.start;
        const start = clamp(Number.isFinite(requestedStart) ? requestedStart : clip.start, 0, Math.max(0, current.duration - 0.5));
        const requestedDuration = patch.duration === undefined ? clip.duration : patch.duration;
        const duration = clamp(
          Number.isFinite(requestedDuration) ? requestedDuration : clip.duration,
          0.5,
          Math.max(0.5, current.duration - start),
        );
        return { ...clip, start, duration, end: Math.min(current.duration, start + duration) };
      });
      return { ...current, clips };
    });
  }

  function removePlanClip(index: number) {
    setAnalysis((current) => current ? { ...current, clips: current.clips.filter((_, clipIndex) => clipIndex !== index) } : current);
  }

  function addPlanClip() {
    setAnalysis((current) => {
      if (!current) return current;
      const duration = Math.min(15, Math.max(0.5, current.duration));
      const lastClip = current.clips[current.clips.length - 1];
      const start = lastClip
        ? clamp(lastClip.end + 1, 0, Math.max(0, current.duration - duration))
        : 0;
      const clip: ClipPlan = {
        id: `custom-${Date.now()}`,
        title: "Clipe personalizado",
        start,
        end: Math.min(current.duration, start + duration),
        duration: Math.min(duration, current.duration - start),
        score: 100,
        reason: "Trecho definido manualmente",
      };
      return { ...current, clips: [...current.clips, clip] };
    });
  }

  function changeView(next: View) {
    setView(next); setSearchOpen(false); setSearchQuery("");
    if (next === "create") window.scrollTo({ top: 0, behavior: "smooth" });
  }

  async function pasteLink() {
    try {
      const text = (await navigator.clipboard.readText()).trim();
      if (text) {
        updateUrl(text);
        notify("Link colado. Agora é só analisar.");
      } else {
        notify("O clipboard está vazio. Cole o link no campo de texto.");
      }
    } catch {
      document.getElementById("youtube-url")?.focus();
      notify("Toque no campo e use a opção Colar do teclado.");
    }
  }

  function downloadAll() {
    rendered.forEach((clip, index) => window.setTimeout(() => {
      const anchor = document.createElement("a"); anchor.href = clip.downloadUrl || clip.videoUrl; anchor.download = `vr-clipe-${index + 1}.mp4`; anchor.click();
    }, index * 350));
    notify("Iniciando os downloads dos clipes.");
  }

  const viewLabel = view === "create" ? "Criar" : view === "library" ? "Biblioteca" : view === "calendar" ? "Calendário" : "Análises";

  return (
    <div className="app-shell">
      <aside className="sidebar">
        <div className="brand"><LogoMark /><div><strong>vr<span>clip</span></strong><small>STUDIO</small></div></div>
        <div className="workspace-switch"><span className="workspace-avatar">M</span><div><small>ESPAÇO DE TRABALHO</small><strong>Espaço de Miguel</strong></div><ChevronDown size={15} /></div>
        <nav className="side-nav" aria-label="Navegação principal">
          <span className="nav-label">MENU</span>
          {navItems.map((item) => { const Icon = item.icon; return <button key={item.id} className={view === item.id ? "active" : ""} onClick={() => changeView(item.id)}><Icon size={19} /><span>{item.label}</span>{item.id === "library" && rendered.length ? <b>{rendered.length}</b> : null}</button>; })}
          <span className="nav-label second">CONFIGURAÇÕES</span>
          <button onClick={() => openSettings("advanced")}><Settings size={19} /><span>Preferências</span></button>
        </nav>
        <div className="sidebar-bottom">
          <div className="creator-card"><span className="creator-spark"><WandSparkles size={19} /></span><strong>Feito para criadores.</strong><p>Seleção, legendas e exportação em um só lugar.</p><button onClick={() => { changeView("create"); window.setTimeout(() => document.getElementById("how-it-works")?.scrollIntoView({ behavior: "smooth" }), 50); }}>Ver como funciona <ArrowRight size={14} /></button></div>
          <button className="help-button" onClick={() => notify("Dica: cole o link e revise a seleção antes de gerar.")}><CircleHelp size={18} />Central de ajuda</button>
          <div className="sidebar-profile"><span>M</span><div><strong>Miguel</strong><small>Protótipo pessoal</small></div><MoreHorizontal size={17} /></div>
        </div>
      </aside>

      <div className="app-main">
        <header className="topbar">
          <div className="mobile-brand"><LogoMark small /><strong>vr<span>clip</span></strong></div>
          <div className="breadcrumb"><span>Estúdio</span><ChevronRight size={14} /><strong>{viewLabel}</strong></div>
          <div className="topbar-actions">
            {searchOpen ? <div className="search-field"><Search size={16} /><input autoFocus placeholder="Buscar clipes..." value={searchQuery} onChange={(event) => setSearchQuery(event.target.value)} onKeyDown={(event) => { if (event.key === "Enter") changeView("library"); }} /><button onClick={() => { setSearchOpen(false); setSearchQuery(""); }} aria-label="Fechar busca"><X size={15} /></button></div> : <button className="icon-button" onClick={() => setSearchOpen(true)} aria-label="Buscar clipes"><Search size={19} /></button>}
            <button className="icon-button theme-button" onClick={() => setDark((current) => !current)} aria-label={dark ? "Ativar tema claro" : "Ativar tema escuro"}>{dark ? <Sun size={19} /> : <Moon size={19} />}</button>
            <button className="icon-button notification-button" onClick={() => notify("Você está em dia. Nenhuma notificação nova.")} aria-label="Notificações"><Bell size={19} /><i /></button>
            <button className="top-avatar" onClick={() => notify("Miguel · espaço de trabalho pessoal")}>M</button>
          </div>
        </header>

        <main className="main-content">
          {view === "create" ? (
            <>
              <div className="page-heading">
                <div><span className="eyebrow"><span className="eyebrow-line" />SEU ESTÚDIO DE CRIAÇÃO</span><h1>Um vídeo longo.<br /><span>Momentos que prendem.</span></h1><p>Cole o link, escolha o ritmo e transforme o que importa em clipes prontos para revisar.</p></div>
                <div className="hero-badge"><span><Zap size={15} /></span><div><strong>Para Reels, Shorts e TikTok</strong><small>Vertical, horizontal ou quadrado</small></div></div>
              </div>

              <div className="workspace-grid">
                <section className="panel create-panel">
                  <div className="panel-top"><div className="panel-title"><span className="step-number">01</span><div><h2>Comece com um vídeo</h2><p>De onde vem a sua próxima grande ideia?</p></div></div><span className="soft-badge"><Youtube size={14} />YouTube</span></div>
                  <div className={`url-field ${error ? "has-error" : ""}`}><Link2 size={20} /><input
  id="youtube-url"
  aria-label="Link do vídeo do YouTube"
  placeholder="Cole o link do YouTube aqui"
  inputMode="url"
  autoCapitalize="none"
  autoCorrect="off"
  spellCheck={false}
  value={url}
  onChange={(event) => updateUrl(event.target.value)}
  onPaste={(event) => {
    const pasted = event.clipboardData.getData("text").trim();
    if (pasted) {
      event.preventDefault();
      updateUrl(pasted);
    }
  }}
  onKeyDown={(event) => { if (event.key === "Enter") runAnalysis(); }}
/>{url ? <button className="field-clear" onClick={resetProject} aria-label="Limpar link"><X size={16} /></button> : <button className="paste-button" onClick={pasteLink}>Colar</button>}</div>
                  <div className="or-divider"><span /><small>ou importe do seu dispositivo</small><span /></div>
                  <label className="upload-zone" htmlFor="video-upload"><span className="upload-icon"><UploadCloud size={21} /></span><span><strong>Arraste um vídeo ou procure no seu dispositivo</strong><small>MP4, MOV ou WebM · até 500 MB</small></span><span className="browse-button">Procurar</span><input ref={fileInput} id="video-upload" type="file" accept="video/mp4,video/quicktime,video/webm" onChange={(event) => { const selected = event.target.files?.[0] || null; setFile(selected); setUploadId(null); if (selected) { setUrl(""); setAnalysis(null); setRendered([]); setPhase("idle"); setDemoMode(false); setError(""); notify(`${selected.name} selecionado.`); } }} /></label>
                  {file ? <div className="selected-file"><FileVideo size={18} /><div><strong>{file.name}</strong><small>{(file.size / 1024 / 1024).toFixed(1)} MB · pronto para enviar</small></div><button onClick={() => { setFile(null); if (fileInput.current) fileInput.current.value = ""; }} aria-label="Remover arquivo"><X size={16} /></button></div> : null}
                  <div className="mode-section"><div className="section-label"><span>Como você quer criar?</span><small>Escolha um formato</small></div><div className="mode-grid">{modes.map((mode) => <button key={mode.id} className={`mode-card ${settings.mode === mode.id ? "selected" : ""}`} onClick={() => updateSettings({ mode: mode.id })}><span className="mode-check">{settings.mode === mode.id ? <Check size={12} /> : null}</span><ModeArtwork mode={mode.id} /><strong>{mode.title}</strong><p>{mode.description}</p></button>)}</div></div>
                  <div className="create-actions"><button className="primary-button create-button" disabled={phase === "analyzing" || phase === "rendering"} onClick={() => runAnalysis()}>{phase === "analyzing" ? <Loader2 className="spin" size={18} /> : <Sparkles size={18} />}{phase === "analyzing" ? "Analisando vídeo..." : "Analisar e criar clipes"}<ArrowRight size={18} /></button><button className="secondary-button demo-button" disabled={phase === "analyzing" || phase === "rendering"} onClick={() => runAnalysis(true)}><Play size={15} />Testar demonstração</button></div>
                  <p className="create-footnote"><CheckCircle2 size={14} />Você revisa a seleção antes de exportar. Nenhum vídeo é publicado automaticamente.</p>
                  {error ? <div className="error-banner"><AlertCircle size={18} /><div><strong>Não foi possível continuar</strong><p>{error}</p></div><button onClick={() => runAnalysis(true)}>Testar demonstração</button><button className="error-close" onClick={() => { setError(""); setPhase(analysis ? "review" : "idle"); }} aria-label="Fechar erro"><X size={15} /></button></div> : null}
                </section>

                <aside className="panel preferences-panel">
                  <div className="panel-top"><div className="panel-title"><span className="step-number">02</span><div><h2>Seu clipe, do seu jeito</h2><p>Um resumo das preferências</p></div></div><button className="icon-button small-icon" onClick={() => openSettings()} aria-label="Abrir configurações"><SlidersHorizontal size={18} /></button></div>
                  <div className="preference-hero"><div className="preference-art"><ModeArtwork mode={settings.mode} /></div><div><span>SUA SELEÇÃO</span><strong>{settings.clipsCount} {settings.clipsCount === 1 ? "clipe" : "clipes"}</strong><small>{DURATION_LABELS[settings.duration]} · {settings.aspectRatio}</small></div></div>
                  <div className="preference-list">
                    <button onClick={() => openSettings("duration")}><span className="preference-icon"><Clock3 size={17} /></span><span><small>Duração</small><strong>{DURATION_LABELS[settings.duration]}</strong></span><ChevronRight size={16} /></button>
                    <button onClick={() => openSettings("framing")}><span className="preference-icon"><span className="ratio-icon">{settings.aspectRatio.replace(":", "×")}</span></span><span><small>Formato</small><strong>{settings.aspectRatio === "9:16" ? "Vertical para redes" : settings.aspectRatio === "1:1" ? "Quadrado para feed" : "Horizontal"}</strong></span><ChevronRight size={16} /></button>
                    <button onClick={() => openSettings("captions")}><span className="preference-icon"><span className="caption-icon">Aa</span></span><span><small>Legendas</small><strong>{settings.captions ? "Ativadas" : "Desativadas"}</strong></span><ChevronRight size={16} /></button>
                    <button onClick={() => openSettings("cleanup")}><span className="preference-icon"><WandSparkles size={17} /></span><span><small>Limpeza</small><strong>{settings.shortenPauses || settings.removeFillers ? "Automática" : "Desativada"}</strong></span><ChevronRight size={16} /></button>
                  </div>
                  <button className="all-options-button" onClick={() => openSettings()}><SlidersHorizontal size={17} />Ver todas as opções<ChevronRight size={16} /></button>
                  <div className="smart-note"><span><Sparkles size={17} /></span><div><strong>Seleção com intenção</strong><p>O Vr combina gancho, ritmo e contexto para sugerir o que melhor funciona.</p></div></div>
                </aside>
              </div>

              {phase === "analyzing" || phase === "rendering" ? <ProcessingState phase={phase} progress={progress} /> : null}
              {phase === "review" && analysis ? (
                <section className="panel results-panel review-panel">
                  <div className="results-heading"><div><span className="eyebrow">SELEÇÃO PRONTA</span><h2>Revise e ajuste os cortes</h2><p>Edite o início e a duração de cada clipe, remova sugeridos ou adicione novos trechos.</p></div><span className={`method-badge ${analysis.selectionMethod}`}>{analysis.selectionMethod === "transcript" ? <CheckCircle2 size={14} /> : <Sparkles size={14} />}{analysis.selectionMethod === "transcript" ? "Baseado na transcrição" : analysis.selectionMethod === "demo" ? "Modo demonstração" : "Sugestão por ritmo"}</span></div>
                  <div className="source-summary"><VideoArtwork thumbnail={analysis.thumbnail} title={analysis.title} /><div><span>FONTE DO VÍDEO</span><h3>{analysis.title}</h3><p>{analysis.channel} · {formatTime(analysis.duration)}</p></div><button className="text-button" onClick={resetProject}><RefreshCw size={15} />Trocar vídeo</button></div>
                  {demoMode ? <div className="demo-notice"><Sparkles size={16} /><span>Você está testando um vídeo de demonstração gerado localmente. Nenhum conteúdo do YouTube foi usado.</span></div> : null}
                  {settingsChanged ? <div className="error-banner inline"><AlertCircle size={17} /><div><strong>Há alterações nas configurações</strong><p>Analise novamente para recalcular os trechos.</p></div><button onClick={() => runAnalysis(demoMode)}>Atualizar seleção</button></div> : null}
                  <div className="section-label results-label"><span>Momentos para cortar</span><small>{analysis.clips.length} {analysis.clips.length === 1 ? "clipe" : "clipes"} · edite antes de exportar</small></div>
                  <div className="plan-grid">{analysis.clips.map((clip, index) => <PlanCard key={clip.id} clip={clip} index={index} totalDuration={analysis.duration} onChange={(patch) => updatePlanClip(index, patch)} onRemove={() => removePlanClip(index)} />)}</div>
                  {analysis.clips.length === 0 ? <p className="empty-clips">Nenhum clipe selecionado. Adicione um trecho para continuar.</p> : null}
                  <div className="results-actions"><button className="secondary-button" onClick={addPlanClip}><Plus size={16} />Adicionar clipe</button><button className="secondary-button" onClick={() => openSettings()}><SlidersHorizontal size={16} />Ajustar configurações</button><button className="primary-button" disabled={settingsChanged || analysis.clips.length === 0} onClick={renderClips}><Sparkles size={17} />Gerar {analysis.clips.length} {analysis.clips.length === 1 ? "clipe" : "clipes"}<ArrowRight size={17} /></button></div>
                </section>
              ) : null}
              {phase === "done" && analysis ? (
                <section className="results-section done-section">
                  <div className="results-heading"><div><span className="eyebrow"><CheckCircle2 size={14} />PROJETO CONCLUÍDO</span><h2>Seus clipes estão prontos</h2><p>Abra a prévia, revise os cortes e baixe no formato escolhido.</p></div><div className="results-actions compact"><button className="secondary-button" onClick={resetProject}><Plus size={16} />Novo projeto</button><button className="primary-button small" onClick={downloadAll}><Download size={16} />Baixar todos</button></div></div>
                  {demoMode ? <div className="demo-notice"><Sparkles size={16} /><span>Estes arquivos foram gerados a partir da demonstração local.</span></div> : null}
                  <div className="clip-grid">{rendered.map((clip, index) => <ClipCard key={clip.mediaId} clip={clip} index={index} analysis={analysis} onOpen={setSelectedClip} />)}</div>
                </section>
              ) : null}
              {phase === "idle" ? (
                <div className="below-grid" id="how-it-works">
                  <section className="panel how-panel"><div className="panel-heading"><div><span className="eyebrow">SIMPLES DO INÍCIO AO FIM</span><h2>Do link ao clipe, sem complicação</h2></div><span className="mini-spark"><Sparkles size={18} /></span></div><div className="steps-row"><div><span>1</span><p><strong>Cole o link</strong><small>YouTube ou seu arquivo</small></p></div><i /><div><span>2</span><p><strong>Revise a seleção</strong><small>Veja os melhores momentos</small></p></div><i /><div><span>3</span><p><strong>Baixe e compartilhe</strong><small>Seu clipe, no seu ritmo</small></p></div></div></section>
                  <section className="panel recent-panel"><div className="panel-heading"><div><span className="eyebrow">SEUS PROJETOS</span><h2>Recentes</h2></div><button className="text-button" onClick={() => changeView("library")}>Ver biblioteca <ChevronRight size={14} /></button></div><div className="recent-empty"><span><FolderOpen size={22} /></span><div><strong>Nenhum clipe por aqui ainda</strong><p>Seus clipes gerados aparecerão neste espaço.</p></div></div></section>
                </div>
              ) : null}
            </>
          ) : null}
          {view === "library" ? <div className="secondary-page"><div className="page-heading compact"><div><span className="eyebrow">SEUS ARQUIVOS</span><h1>Biblioteca</h1><p>Todos os clipes que você criou em um só lugar.</p></div><button className="primary-button" onClick={() => changeView("create")}><Plus size={17} />Novo clipe</button></div>{rendered.length && analysis ? <div className="clip-grid library-grid">{filteredClips.map((clip) => <ClipCard key={clip.mediaId} clip={clip} index={rendered.indexOf(clip)} analysis={analysis} onOpen={setSelectedClip} />)}</div> : <section className="panel"><EmptyLibrary onCreate={() => changeView("create")} /></section>}{searchQuery && rendered.length > 0 && filteredClips.length === 0 ? <p className="no-results">Nenhum clipe encontrado para “{searchQuery}”.</p> : null}</div> : null}
          {view === "calendar" ? <CalendarView onCreate={() => changeView("create")} /> : null}
          {view === "analytics" ? <AnalyticsView clips={rendered} /> : null}
        </main>
      </div>

      <nav className="mobile-nav" aria-label="Navegação móvel">{navItems.map((item) => { const Icon = item.icon; return <button key={item.id} className={view === item.id ? "active" : ""} onClick={() => changeView(item.id)}><Icon size={21} /><span>{item.label}</span></button>; })}<button onClick={() => openSettings("advanced")}><Settings size={21} /><span>Ajustes</span></button></nav>

      {settingsOpen ? <SettingsPanel settings={settings} onChange={updateSettings} onClose={() => setSettingsOpen(false)} initialTab={settingsTab} /> : null}
      {selectedClip ? <div className="modal-backdrop clip-modal-backdrop" onMouseDown={(event) => { if (event.target === event.currentTarget) setSelectedClip(null); }}><section className="clip-modal" role="dialog" aria-modal="true" aria-label="Prévia do clipe"><header><div><span className="eyebrow">PRÉVIA DO CLIPE</span><h2>{selectedClip.title}</h2></div><button className="icon-button" onClick={() => setSelectedClip(null)} aria-label="Fechar prévia"><X size={20} /></button></header><video src={selectedClip.videoUrl} controls playsInline preload="metadata" /><div className="clip-modal-footer"><span><Clock3 size={15} />{formatTime(selectedClip.duration)} · {settings.aspectRatio}</span><a className="primary-button small" href={selectedClip.downloadUrl || selectedClip.videoUrl} download><Download size={16} />Baixar MP4</a></div></section></div> : null}
      {toast ? <div className="toast" role="status"><CheckCircle2 size={18} /><span>{toast}</span><button onClick={() => setToast("")} aria-label="Fechar aviso"><X size={15} /></button></div> : null}
    </div>
  );
}
