import type { CaptionCue, ClipSettings, VideoAnalysis } from "../types";
import { buildClipPlan, normalizeYouTubeUrl, parseSrv3, parseVtt } from "../clips";
import { runYtDlp } from "./media";

const DEMO_CUES: CaptionCue[] = [
  { start: 2, end: 7, text: "Você nunca imagina o resultado" },
  { start: 9, end: 15, text: "Mas o erro mudava tudo" },
  { start: 24, end: 31, text: "O segredo estava nesta decisão" },
  { start: 39, end: 46, text: "E o resultado surpreendeu" },
  { start: 68, end: 75, text: "Agora você sabe o que fazer" },
  { start: 91, end: 99, text: "Essa foi a virada da história" },
  { start: 126, end: 134, text: "O número que ninguém esperava" },
  { start: 155, end: 163, text: "É assim que aconteceu" },
  { start: 184, end: 192, text: "E o melhor veio depois" },
  { start: 211, end: 219, text: "Salve este momento" },
];

export function getDemoAnalysis(settings: ClipSettings): VideoAnalysis {
  const base = {
    id: "demo",
    title: "Demonstração · uma história em três momentos",
    channel: "Vr Studio",
    duration: 240,
    thumbnail: "",
    url: "demo",
  };
  const clips = buildClipPlan({ ...base, captionCues: DEMO_CUES }, settings);
  return { ...base, clips, selectionMethod: "demo", demo: true };
}

async function fetchCaptionCues(info: any): Promise<CaptionCue[]> {
  const groups = info?.automatic_captions || info?.subtitles || {};
  const entries = Object.entries(groups) as [string, any[]][];
  const preferred = entries.find(([language]) => ["pt", "pt-BR", "pt-BR", "en", "en-US"].includes(language)) || entries[0];
  if (!preferred) return [];
  const formats = preferred[1] || [];
  const format = formats.find((item) => item.ext === "vtt") || formats.find((item) => item.ext === "srv3") || formats.find((item) => item.ext === "srv1") || formats[0];
  if (!format?.url) return [];
  try {
    const response = await fetch(format.url, { signal: AbortSignal.timeout(15_000) });
    if (!response.ok) return [];
    const text = await response.text();
    if (format.ext === "vtt" || text.includes("WEBVTT")) return parseVtt(text);
    if (format.ext === "srv3" || text.includes("<timedtext")) return parseSrv3(text);
    return parseVtt(text);
  } catch {
    // Captions are an enhancement. Metadata and heuristic suggestions still work.
    return [];
  }
}

export async function getYouTubeAnalysis(url: string, settings: ClipSettings): Promise<VideoAnalysis> {
  const normalized = normalizeYouTubeUrl(url);
  if (!normalized) throw new Error("Cole um link válido do YouTube.");
  const { stdout } = await runYtDlp(
    ["--dump-json", "--skip-download", "--no-playlist", normalized],
    90_000,
  );
  let info: any;
  try {
    info = JSON.parse(stdout);
  } catch {
    throw new Error("O YouTube retornaou metadados inválidos.");
  }
  const duration = Number(info.duration);
  if (!Number.isFinite(duration) || duration < 5) {
    throw new Error("Este vídeo é muito curto ou está ao vivo. Use um vídeo gravado com pelo menos 5 segundos.");
  }
  const captionCues = await fetchCaptionCues(info);
  const id = String(info.id || normalized.split("v=")[1] || "youtube");
  const base = {
    id,
    title: String(info.title || "Vídeo do YouTube"),
    channel: String(info.uploader || info.channel || "YouTube"),
    duration,
    thumbnail: String(info.thumbnail || `https://i.ytimg.com/vi/${id}/hqdefault.jpg`),
    url: normalized,
  };
  const clips = buildClipPlan({ ...base, captionCues }, settings);
  return {
    ...base,
    clips,
    selectionMethod: captionCues.length ? "transcript" : "heuristic",
  };
}
