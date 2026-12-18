export type CreateMode = "highlights" | "series" | "full";
export type DurationChoice = "auto" | "short" | "medium" | "long" | "custom";
export type AspectRatio = "9:16" | "1:1" | "16:9";
export type Framing = "auto" | "full" | "speaker" | "split" | "landscape";
export type CaptionStyle =
  | "default"
  | "hormozi"
  | "mrbeast"
  | "minimal"
  | "tiktok"
  | "neon"
  | "podcast"
  | "emoji"
  | "behind";
export type EditStyle = "off" | "subtle" | "strong" | "max";

export type ClipSettings = {
  mode: CreateMode;
  duration: DurationChoice;
  customDuration: number;
  clipsCount: number;
  aspectRatio: AspectRatio;
  framing: Framing;
  captions: boolean;
  captionStyle: CaptionStyle;
  captionSize: number;
  captionPosition: "bottom" | "middle" | "top";
  hookTitle: boolean;
  hookText: string;
  shortenPauses: boolean;
  removeFillers: boolean;
  trimIntro: boolean;
  silenceThreshold: number;
  language: string;
  editStyle: EditStyle;
  broll: boolean;
  music: boolean;
  soundEffects: boolean;
  transitions: "none" | "cut" | "dissolve" | "zoom";
  selection: "viral" | "retention" | "balanced";
  quality: "720p" | "1080p";
};

export type CaptionCue = {
  start: number;
  end: number;
  text: string;
};

export type ClipPlan = {
  id: string;
  title: string;
  start: number;
  end: number;
  duration: number;
  score: number;
  reason: string;
  caption?: string;
};

export type VideoAnalysis = {
  id: string;
  title: string;
  channel: string;
  duration: number;
  thumbnail: string;
  url: string;
  clips: ClipPlan[];
  selectionMethod: "transcript" | "heuristic" | "demo";
  demo?: boolean;
};

export type RenderedClip = ClipPlan & {
  videoUrl: string;
  downloadUrl: string;
  mediaId: string;
};

export type RenderResult = {
  analysis: VideoAnalysis;
  clips: RenderedClip[];
};

export const DEFAULT_SETTINGS: ClipSettings = {
  mode: "highlights",
  duration: "medium",
  customDuration: 45,
  clipsCount: 3,
  aspectRatio: "9:16",
  framing: "auto",
  captions: true,
  captionStyle: "default",
  captionSize: 58,
  captionPosition: "bottom",
  hookTitle: true,
  hookText: "O momento que mudou tudo",
  shortenPauses: true,
  removeFillers: true,
  trimIntro: false,
  silenceThreshold: 1.2,
  language: "pt",
  editStyle: "subtle",
  broll: false,
  music: false,
  soundEffects: false,
  transitions: "cut",
  selection: "viral",
  quality: "720p",
};

export const DURATION_LABELS: Record<DurationChoice, string> = {
  auto: "Automática",
  short: "Curto · 15–30 s",
  medium: "Médio · 30–60 s",
  long: "Longo · 1–2 min",
  custom: "Personalizada",
};

export const CAPTION_STYLE_LABELS: Record<CaptionStyle, string> = {
  default: "Default",
  hormozi: "Hormozi",
  mrbeast: "MrBeast",
  minimal: "Minimal",
  tiktok: "TikTok",
  neon: "Neon",
  podcast: "Podcast",
  emoji: "Emoji Drop",
  behind: "Atrás da Cabeça",
};
