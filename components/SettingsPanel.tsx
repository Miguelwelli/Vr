"use client";

import { useEffect, useState } from "react";
import {
  Check,
  ChevronDown,
  Clock3,
  Crop,
  Film,
  Music2,
  RotateCcw,
  Settings2,
  SlidersHorizontal,
  Sparkles,
  Type,
  Volume2,
  WandSparkles,
  X,
  Zap,
} from "lucide-react";
import {
  CAPTION_STYLE_LABELS,
  DEFAULT_SETTINGS,
  DURATION_LABELS,
  type CaptionStyle,
  type ClipSettings,
  type DurationChoice,
} from "@/lib/types";
import { CaptionPreview, FramingArtwork } from "./Artwork";

export type SettingsTab = "duration" | "captions" | "framing" | "cleanup" | "editing" | "advanced";

type Props = {
  settings: ClipSettings;
  onChange: (patch: Partial<ClipSettings>) => void;
  onClose: () => void;
  initialTab?: SettingsTab;
};

const tabs: { id: SettingsTab; label: string; icon: typeof Clock3 }[] = [
  { id: "duration", label: "Duração", icon: Clock3 },
  { id: "captions", label: "Legendas", icon: Type },
  { id: "framing", label: "Enquadramento", icon: Crop },
  { id: "cleanup", label: "Limpeza", icon: WandSparkles },
  { id: "editing", label: "Edição", icon: Zap },
  { id: "advanced", label: "Avançado", icon: Settings2 },
];

function Toggle({ checked, onChange, label }: { checked: boolean; onChange: () => void; label: string }) {
  return (
    <button type="button" role="switch" aria-checked={checked} aria-label={label} className={`toggle ${checked ? "is-on" : ""}`} onClick={onChange}>
      <span />
    </button>
  );
}

function FieldLabel({ children, hint }: { children: React.ReactNode; hint?: string }) {
  return <div className="field-label"><span>{children}</span>{hint ? <small>{hint}</small> : null}</div>;
}

export default function SettingsPanel({ settings, onChange, onClose, initialTab = "duration" }: Props) {
  const [activeTab, setActiveTab] = useState<SettingsTab>(initialTab);
  useEffect(() => setActiveTab(initialTab), [initialTab]);
  const setValue = (key: keyof ClipSettings, value: string | number | boolean) => {
    onChange({ [key]: value } as Partial<ClipSettings>);
  };
  const reset = () => onChange(DEFAULT_SETTINGS);

  return (
    <div className="modal-backdrop" role="presentation" onMouseDown={(event) => { if (event.target === event.currentTarget) onClose(); }}>
      <section className="settings-drawer" role="dialog" aria-modal="true" aria-labelledby="settings-title">
        <header className="drawer-header">
          <div>
            <span className="eyebrow">PERSONALIZE SEU PROJETO</span>
            <h2 id="settings-title">Configurar clipes</h2>
          </div>
          <button className="icon-button" onClick={onClose} aria-label="Fechar configurações"><X size={20} /></button>
        </header>
        <div className="settings-tabs" role="tablist">
          {tabs.map((tab) => {
            const Icon = tab.icon;
            return <button key={tab.id} role="tab" aria-selected={activeTab === tab.id} className={activeTab === tab.id ? "active" : ""} onClick={() => setActiveTab(tab.id)}><Icon size={16} />{tab.label}</button>;
          })}
        </div>
        <div className="drawer-body">
          {activeTab === "duration" ? (
            <div className="settings-section">
              <div className="settings-section-heading"><span className="section-icon"><Clock3 size={19} /></span><div><h3>Duração do clipe</h3><p>Escolha o ritmo ideal para cada momento.</p></div></div>
              <div className="choice-grid duration-grid">
                {(["auto", "short", "medium", "long", "custom"] as DurationChoice[]).map((choice) => (
                  <button key={choice} className={`choice-card ${settings.duration === choice ? "selected" : ""}`} onClick={() => setValue("duration", choice)}>
                    <span className="choice-radio">{settings.duration === choice ? <Check size={13} /> : null}</span>
                    <strong>{choice === "auto" ? "Automática" : choice === "short" ? "Curto" : choice === "medium" ? "Médio" : choice === "long" ? "Longo" : "Personalizada"}</strong>
                    <small>{choice === "auto" ? "O Vr decide pelo contexto" : choice === "short" ? "15–30 segundos" : choice === "medium" ? "30–60 segundos" : choice === "long" ? "1–2 minutos" : "Defina seus segundos"}</small>
                  </button>
                ))}
              </div>
              {settings.duration === "custom" ? <label className="input-with-suffix"><input type="number" min={5} max={120} value={settings.customDuration} onChange={(event) => setValue("customDuration", Number(event.target.value))} /><span>segundos</span></label> : null}
              <div className="setting-row">
                <div><strong>Quantidade de clipes</strong><p>Máximo de 8 sugestões por análise.</p></div>
                <div className="number-stepper"><button onClick={() => setValue("clipsCount", Math.max(1, settings.clipsCount - 1))} aria-label="Diminuir quantidade">−</button><input aria-label="Quantidade de clipes" type="number" min={1} max={8} value={settings.clipsCount} onChange={(event) => setValue("clipsCount", Math.min(8, Math.max(1, Number(event.target.value))))} /><button onClick={() => setValue("clipsCount", Math.min(8, settings.clipsCount + 1))} aria-label="Aumentar quantidade">+</button></div>
              </div>
              <div className="setting-row column-row">
                <FieldLabel hint="Como o Vr prioriza os trechos?">Critério de seleção</FieldLabel>
                <div className="segmented-control selection-control">
                  {(["viral", "retention", "balanced"] as const).map((item) => <button key={item} className={settings.selection === item ? "active" : ""} onClick={() => setValue("selection", item)}>{item === "viral" ? "Apelo viral" : item === "retention" ? "Retenção" : "Equilíbrio"}</button>)}
                </div>
              </div>
              <p className="helper-copy">A duração desejada é aplicada antes da remoção de pausas e vícios de linguagem.</p>
            </div>
          ) : null}

          {activeTab === "captions" ? (
            <div className="settings-section">
              <div className="setting-row caption-toggle-row"><div><strong>Legendas</strong><p>Adicione texto sincronizado ao clipe.</p></div><Toggle checked={settings.captions} onChange={() => setValue("captions", !settings.captions)} label="Ativar legendas" /></div>
              <FieldLabel>Estilo da legenda</FieldLabel>
              <div className="caption-style-grid">
                {(Object.keys(CAPTION_STYLE_LABELS) as CaptionStyle[]).map((style) => <button key={style} className={`caption-style-card ${settings.captionStyle === style ? "selected" : ""}`} onClick={() => setValue("captionStyle", style)}><CaptionPreview style={style} /><span>{CAPTION_STYLE_LABELS[style]}{settings.captionStyle === style ? <Check size={14} /> : null}</span></button>)}
              </div>
              <div className="setting-row column-row"><FieldLabel hint={`${settings.captionSize} px`}>Tamanho do texto</FieldLabel><input className="range-input" type="range" min={36} max={88} value={settings.captionSize} onChange={(event) => setValue("captionSize", Number(event.target.value))} /></div>
              <label className="select-field"><span>Posição no quadro</span><div><select value={settings.captionPosition} onChange={(event) => setValue("captionPosition", event.target.value)}><option value="bottom">Na parte de baixo</option><option value="middle">No centro</option><option value="top">No topo</option></select><ChevronDown size={16} /></div></label>
              <div className="setting-row caption-toggle-row"><div><strong>Título de abertura</strong><p>Um gancho nos primeiros segundos.</p></div><Toggle checked={settings.hookTitle} onChange={() => setValue("hookTitle", !settings.hookTitle)} label="Ativar título de abertura" /></div>
              {settings.hookTitle ? <label className="text-field"><span>Texto do gancho</span><input value={settings.hookText} maxLength={65} onChange={(event) => setValue("hookText", event.target.value)} /></label> : null}
            </div>
          ) : null}

          {activeTab === "framing" ? (
            <div className="settings-section">
              <div className="settings-section-heading"><span className="section-icon"><Crop size={19} /></span><div><h3>Enquadramento</h3><p>Decida como o vídeo ocupa o quadro.</p></div></div>
              <FieldLabel>Formato de saída</FieldLabel>
              <div className="aspect-grid">{(["9:16", "1:1", "16:9"] as const).map((ratio) => <button key={ratio} className={settings.aspectRatio === ratio ? "selected" : ""} onClick={() => setValue("aspectRatio", ratio)}><span className={`aspect-shape aspect-${ratio.replace(":", "-")}`} /><strong>{ratio}</strong><small>{ratio === "9:16" ? "Reels, Shorts e TikTok" : ratio === "1:1" ? "Publicações quadradas" : "YouTube e apresentações"}</small></button>)}</div>
              <FieldLabel>Estilo de enquadramento</FieldLabel>
              <div className="framing-grid">
                {(["auto", "full", "speaker", "split", "landscape"] as const).map((framing) => <button key={framing} className={`framing-card ${settings.framing === framing ? "selected" : ""}`} onClick={() => setValue("framing", framing)}><FramingArtwork type={framing} /><span><strong>{framing === "auto" ? "Auto" : framing === "full" ? "Imagem completa" : framing === "speaker" ? "Panorâmica do falante" : framing === "split" ? "Tela dividida" : "Horizontal"}</strong><small>{framing === "auto" ? "Adapta-se ao contexto" : framing === "full" ? "Mostra todo o vídeo" : framing === "speaker" ? "Segue quem está falando" : framing === "split" ? "Dois falantes, um sobre o outro" : "Mantém a orientação original"}</small></span>{settings.framing === framing ? <Check className="framing-check" size={16} /> : null}</button>)}
              </div>
            </div>
          ) : null}

          {activeTab === "cleanup" ? (
            <div className="settings-section">
              <div className="settings-section-heading"><span className="section-icon"><WandSparkles size={19} /></span><div><h3>Limpeza do clipe</h3><p>Deixe a fala mais fluida sem perder o natural.</p></div></div>
              <div className="cleanup-list">
                <div className="setting-row"><div><strong>Encurtar pausas longas</strong><p>Corta silêncio além do limite, mantendo uma respiração curta.</p></div><Toggle checked={settings.shortenPauses} onChange={() => setValue("shortenPauses", !settings.shortenPauses)} label="Encurtar pausas longas" /></div>
                <div className="setting-row"><div><strong>Remover palavras de preenchimento</strong><p>“Um”, “uh”, “erm” e sons parecidos.</p></div><Toggle checked={settings.removeFillers} onChange={() => setValue("removeFillers", !settings.removeFillers)} label="Remover palavras de preenchimento" /></div>
                <div className="setting-row"><div><strong>Remover introdução e encerramento</strong><p>Começa direto no momento que interessa.</p></div><Toggle checked={settings.trimIntro} onChange={() => setValue("trimIntro", !settings.trimIntro)} label="Remover introdução e encerramento" /></div>
              </div>
              <div className="setting-row column-row"><FieldLabel hint={`${settings.silenceThreshold.toFixed(1)} s`}>Limite de silêncio</FieldLabel><input className="range-input" type="range" min={0.4} max={3} step={0.1} value={settings.silenceThreshold} onChange={(event) => setValue("silenceThreshold", Number(event.target.value))} /></div>
              <label className="select-field"><span>Idioma da transcrição</span><div><select value={settings.language} onChange={(event) => setValue("language", event.target.value)}><option value="pt">Português (Brasil)</option><option value="en">Inglês</option><option value="es">Espanhol</option><option value="auto">Detectar automaticamente</option></select><ChevronDown size={16} /></div></label>
              <p className="helper-copy">A remoção de vícios de fala usa a transcrição quando ela está disponível.</p>
            </div>
          ) : null}

          {activeTab === "editing" ? (
            <div className="settings-section">
              <div className="settings-section-heading"><span className="section-icon"><Zap size={19} /></span><div><h3>Intensidade da edição</h3><p>Do corte limpo a um ritmo mais enérgico.</p></div></div>
              <div className="choice-grid edit-grid">
                {(["off", "subtle", "strong", "max"] as const).map((style) => <button key={style} className={`choice-card edit-choice ${settings.editStyle === style ? "selected" : ""}`} onClick={() => setValue("editStyle", style)}><span className="wave bars">{Array.from({ length: style === "off" ? 3 : style === "subtle" ? 5 : style === "strong" ? 7 : 9 }).map((_, index) => <i key={index} style={{ height: `${8 + ((index * 7) % 22)}px` }} />)}</span><strong>{style === "off" ? "Desligada" : style === "subtle" ? "Sutil" : style === "strong" ? "Forte" : "Máxima"}</strong><small>{style === "off" ? "Cortes limpos" : style === "subtle" ? "Reenquadra de vez em quando" : style === "strong" ? "Impactos nos momentos-chave" : "Ritmo e música mais intensos"}</small></button>)}
              </div>
              <div className="cleanup-list advanced-toggles">
                <div className="setting-row"><div><span className="row-title-icon"><Film size={17} /></span><div><strong>B-roll</strong><p>Adiciona imagens de apoio quando a fala cita algo.</p></div></div><Toggle checked={settings.broll} onChange={() => setValue("broll", !settings.broll)} label="Ativar B-roll" /></div>
                <div className="setting-row"><div><span className="row-title-icon"><Music2 size={17} /></span><div><strong>Trilha de fundo</strong><p>Adiciona música nos momentos que importam.</p></div></div><Toggle checked={settings.music} onChange={() => setValue("music", !settings.music)} label="Ativar trilha de fundo" /></div>
                <div className="setting-row"><div><span className="row-title-icon"><Volume2 size={17} /></span><div><strong>Efeitos sonoros</strong><p>Destaca transições e impactos.</p></div></div><Toggle checked={settings.soundEffects} onChange={() => setValue("soundEffects", !settings.soundEffects)} label="Ativar efeitos sonoros" /></div>
              </div>
              <label className="select-field"><span>Transição entre cenas</span><div><select value={settings.transitions} onChange={(event) => setValue("transitions", event.target.value)}><option value="none">Sem transição</option><option value="cut">Corte direto</option><option value="dissolve">Dissolve</option><option value="zoom">Zoom suave</option></select><ChevronDown size={16} /></div></label>
              <div className="info-note"><Sparkles size={17} /><p>Ligue as edições para adicionar reenquadres, efeitos e música nos momentos que importam.</p></div>
            </div>
          ) : null}

          {activeTab === "advanced" ? (
            <div className="settings-section">
              <div className="settings-section-heading"><span className="section-icon"><SlidersHorizontal size={19} /></span><div><h3>Configurações avançadas</h3><p>Ajuste fino para o seu fluxo de trabalho.</p></div></div>
              <div className="setting-row"><div><strong>Quantidade máxima de clipes</strong><p>Uma quantidade máxima por projeto.</p></div><div className="number-stepper"><button onClick={() => setValue("clipsCount", Math.max(1, settings.clipsCount - 1))}>−</button><input aria-label="Quantidade máxima de clipes" type="number" min={1} max={8} value={settings.clipsCount} onChange={(event) => setValue("clipsCount", Math.min(8, Math.max(1, Number(event.target.value))))} /><button onClick={() => setValue("clipsCount", Math.min(8, settings.clipsCount + 1))}>+</button></div></div>
              <label className="select-field"><span>Qualidade de exportação</span><div><select value={settings.quality} onChange={(event) => setValue("quality", event.target.value)}><option value="720p">HD · 720p</option><option value="1080p">Full HD · 1080p</option></select><ChevronDown size={16} /></div></label>
              <label className="select-field"><span>Formato do arquivo</span><div><select disabled><option>MP4 · H.264</option></select><ChevronDown size={16} /></div></label>
              <div className="info-note"><Settings2 size={17} /><p>As preferências são salvas neste navegador. A publicação no WhatsApp e no YouTube será adicionada na próxima etapa.</p></div>
              <button className="text-button reset-button" onClick={reset}><RotateCcw size={15} />Restaurar todas as configurações</button>
            </div>
          ) : null}
        </div>
        <footer className="drawer-footer"><span><Check size={15} />Alterações salvas automaticamente</span><button className="primary-button small" onClick={onClose}>Concluir <Check size={16} /></button></footer>
      </section>
    </div>
  );
}
