import type {
  CaptionCue,
  ClipPlan,
  ClipSettings,
  DurationChoice,
  VideoAnalysis,
} from "./types";

export function clamp(value: number, min: number, max: number) {
  return Math.min(max, Math.max(min, value));
}

export function formatTime(seconds: number) {
  const safe = Math.max(0, Math.round(seconds));
  const minutes = Math.floor(safe / 60);
  const rest = safe % 60;
  return `${minutes}:${String(rest).padStart(2, "0")}`;
}

export function getYouTubeId(value: string) {
  const input = value.trim();
  if (!input) return null;
  if (/^[a-zA-Z0-9_-]{11}$/.test(input)) return input;
  try {
    const url = new URL(input.includes("://") ? input : `https://${input}`);
    const host = url.hostname.replace(/^www\./, "").replace(/^m\./, "");
    let id: string | null = null;
    if (host === "youtu.be") id = url.pathname.split("/").filter(Boolean)[0] || null;
    if (host === "youtube.com" || host === "youtube-nocookie.com") {
      id = url.searchParams.get("v");
      if (!id) {
        const parts = url.pathname.split("/").filter(Boolean);
        if (["shorts", "embed", "live"].includes(parts[0])) id = parts[1] || null;
      }
    }
    return id && /^[a-zA-Z0-9_-]{11}$/.test(id) ? id : null;
  } catch {
    return null;
  }
}

export function normalizeYouTubeUrl(value: string) {
  const id = getYouTubeId(value);
  return id ? `https://www.youtube.com/watch?v=${id}` : null;
}

export function durationRange(choice: DurationChoice, custom = 45): [number, number] {
  if (choice === "short") return [15, 30];
  if (choice === "medium") return [30, 60];
  if (choice === "long") return [60, 120];
  if (choice === "custom") return [Math.max(5, custom), Math.max(5, custom)];
  return [20, 45];
}

const VIRAL_WORDS = [
  "você",
  "não",
  "nunca",
  "segredo",
  "erro",
  "resultado",
  "como",
  "por que",
  "importante",
  "mudança",
  "milhao",
  "milhões",
  "cresceu",
  "receita",
  "secret",
  "wrong",
  "right",
  "never",
  "because",
  "here is",
];

function normalizeText(text: string) {
  return text
    .normalize("NFD")
    .replace(/[\u0300-\u036f]/g, "")
    .toLowerCase()
    .replace(/[^a-z0-9\s]/g, " ");
}

function scoreCaption(cue: CaptionCue, index: number, total: number) {
  const text = normalizeText(cue.text);
  let score = 35 + Math.min(25, cue.text.split(/\s+/).length * 2);
  for (const word of VIRAL_WORDS) {
    if (text.includes(word)) score += 12;
  }
  if (/[?！？]/.test(cue.text)) score += 12;
  if (/\d/.test(cue.text)) score += 8;
  if (cue.end - cue.start < 5) score += 5;
  if (index === 0) score += 4;
  if (index / Math.max(1, total) > 0.85) score -= 5;
  return score;
}

function titleFromCue(cue?: CaptionCue, index = 0) {
  if (!cue) {
    return ["O momento que mudou tudo", "O erro que você cometeu", "O resultado surpreendeu"][index % 3];
  }
  const clean = cue.text.replace(/\s+/g, " ").trim();
  if (!clean) return "Um momento para não perder";
  const words = clean.split(" ");
  const selected = words.slice(0, words.length > 9 ? 8 : words.length).join(" ");
  return selected.charAt(0).toUpperCase() + selected.slice(1);
}

function evenlySpacedClips(duration: number, count: number, minLength: number, maxLength: number): ClipPlan[] {
  const safeDuration = Math.max(8, duration || 120);
  const length = clamp(Math.round((minLength + maxLength) / 2), 5, Math.max(5, safeDuration - 1));
  const clips: ClipPlan[] = [];
  for (let index = 0; index < count; index += 1) {
    const slot = safeDuration / count;
    const start = clamp(index * slot + Math.max(0, (slot - length) / 2), 0, Math.max(0, safeDuration - length));
    const end = Math.min(safeDuration, start + length);
    clips.push({
      id: `suggested-${index + 1}`,
      title: titleFromCue(undefined, index),
      start: Math.round(start * 10) / 10,
      end: Math.round(end * 10) / 10,
      duration: Math.round((end - start) * 10) / 10,
      score: Math.round(88 - index * 4),
      reason: index === 0 ? "Abertura com gancho" : "Trecho com boa densidade de fala",
    });
  }
  return clips;
}

export function cuesFromYouTubeInfo(info: any): CaptionCue[] {
  const captionGroups = info?.automatic_captions || info?.subtitles || {};
  const groups = Object.entries(captionGroups) as [string, any[]][];
  for (const [language, formats] of groups) {
    if (language !== "pt" && language !== "pt-BR" && language !== "en" && language !== "en-US") continue;
    const format = formats.find((item) => item.ext === "vtt") || formats.find((item) => item.ext === "srv3") || formats[0];
    if (!format?.url) continue;
    // The server fetches the selected caption track before calling this parser.
    return (info.__captionCues as CaptionCue[]) || [];
  }
  return (info.__captionCues as CaptionCue[]) || [];
}

export function buildClipPlan(
  analysis: { duration: number; captionCues?: CaptionCue[] },
  settings: ClipSettings,
): ClipPlan[] {
  const [minLength, maxLength] = durationRange(settings.duration, settings.customDuration);
  const count = clamp(Math.round(settings.clipsCount || 3), 1, 8);
  const cues = analysis.captionCues || [];
  if (!cues.length || settings.mode === "full") {
    return evenlySpacedClips(analysis.duration, count, minLength, maxLength);
  }

  const length = clamp(Math.round((minLength + maxLength) / 2), 5, Math.max(5, analysis.duration - 1));
  const candidates: ClipPlan[] = cues.map((cue, index) => {
    const start = clamp(cue.start - 1.5, 0, Math.max(0, analysis.duration - length));
    const end = Math.min(analysis.duration, start + length);
    return {
      id: `transcript-${index}`,
      title: titleFromCue(cue, index),
      start: Math.round(start * 10) / 10,
      end: Math.round(end * 10) / 10,
      duration: Math.round((end - start) * 10) / 10,
      score: Math.round(scoreCaption(cue, index, cues.length)),
      reason: "Trecho com gancho e boa retenção",
      caption: cue.text,
    };
  });

  candidates.sort((a, b) => b.score - a.score);
  const selected: ClipPlan[] = [];
  for (const candidate of candidates) {
    const overlaps = selected.some((item) => Math.abs(item.start - candidate.start) < length * 0.65);
    if (!overlaps) selected.push(candidate);
    if (selected.length === count) break;
  }
  if (selected.length < count) {
    const filler = evenlySpacedClips(analysis.duration, count, minLength, maxLength);
    for (const item of filler) {
      if (selected.length >= count) break;
      if (!selected.some((selectedItem) => Math.abs(selectedItem.start - item.start) < 5)) selected.push(item);
    }
  }
  return selected.slice(0, count).map((clip, index) => ({ ...clip, id: `clip-${index + 1}` }));
}

export function parseVtt(text: string): CaptionCue[] {
  const cues: CaptionCue[] = [];
  const blocks = text.replace(/\r/g, "").split(/\n\n+/);
  for (const block of blocks) {
    const lines = block.split("\n").filter(Boolean);
    const timingIndex = lines.findIndex((line) => line.includes("-->"));
    if (timingIndex < 0) continue;
    const [startText, endText] = lines[timingIndex].split("-->");
    const parse = (value: string) => {
      const parts = value.trim().split(":").map(Number);
      if (parts.length === 3) return parts[0] * 3600 + parts[1] * 60 + parts[2];
      if (parts.length === 2) return parts[0] * 60 + parts[1];
      return 0;
    };
    const start = parse(startText);
    const end = parse(endText.split(" ")[0]);
    const captionText = lines
      .slice(timingIndex + 1)
      .join(" ")
      .replace(/<[^>]+>/g, "")
      .replace(/&amp;/g, "&")
      .replace(/&quot;/g, '"')
      .trim();
    if (captionText) cues.push({ start, end, text: captionText });
  }
  return cues;
}

export function parseSrv3(text: string): CaptionCue[] {
  const cues: CaptionCue[] = [];
  const regex = /<text start="([\d.]+)" dur="([\d.]+)"[^>]*>([\s\S]*?)<\/text>/g;
  let match: RegExpExecArray | null;
  while ((match = regex.exec(text))) {
    const start = Number(match[1]);
    const duration = Number(match[2]);
    const captionText = match[3].replace(/<[^>]+>/g, "").replace(/\n/g, " ").trim();
    if (captionText) cues.push({ start, end: start + duration, text: captionText });
  }
  return cues;
}
