import { existsSync, mkdirSync, readdirSync, readFileSync, rmSync, statSync } from "node:fs";
import { randomUUID } from "node:crypto";
import { join } from "node:path";
import { tmpdir } from "node:os";
import type { ClipPlan, ClipSettings, RenderedClip, VideoAnalysis } from "../types";
import { clamp } from "../clips";
import { getDemoAnalysis, getYouTubeAnalysis } from "./analysis";
import { getFfmpegPath, runFfmpeg, runYtDlp } from "./media";
import { saveMedia } from "./store";
import { getUpload } from "./uploads";

function findSource(directory: string) {
  const files = readdirSync(directory, { encoding: "utf8" }) as string[];
  const file = files.find((entry: string) => /^source\.(?:.+\.)?(mp4|mkv|webm|mov)$/i.test(entry));
  return file ? join(directory, file) : null;
}

async function makeDemoSource(directory: string) {
  const source = join(directory, "source.mp4");
  await runFfmpeg(
    [
      "-y",
      "-f",
      "lavfi",
      "-i",
      "testsrc=size=640x360:rate=12",
      "-f",
      "lavfi",
      "-i",
      "sine=frequency=220:sample_rate=44100",
      "-t",
      "240",
      "-c:v",
      "libx264",
      "-preset",
      "ultrafast",
      "-pix_fmt",
      "yuv420p",
      "-c:a",
      "aac",
      "-shortest",
      source,
    ],
    180_000,
  );
  return source;
}

async function downloadFullSource(url: string, directory: string) {
  await runYtDlp(
    [
      "--no-playlist",
      "--format",
      "bv*[height<=720]+ba/b[height<=720]/b",
      "--merge-output-format",
      "mp4",
      "--ffmpeg-location",
      getFfmpegPath(),
      "--paths",
      directory,
      "--output",
      "source.%(ext)s",
      "--retries",
      "2",
      url,
    ],
    240_000,
  );
  const source = findSource(directory);
  if (!source) throw new Error("O download do vídeo não gerou um arquivo.");
  return source;
}

async function downloadSection(url: string, directory: string, clip: ClipPlan) {
  await runYtDlp(
    [
      "--no-playlist",
      "--format",
      "bv*[height<=720]+ba/b[height<=720]/b",
      "--merge-output-format",
      "mp4",
      "--download-sections",
      `*${clip.start}-${clip.end}`,
      "--force-keyframes-at-cuts",
      "--ffmpeg-location",
      getFfmpegPath(),
      "--paths",
      directory,
      "--output",
      `section-${clip.id}.%(ext)s`,
      "--retries",
      "2",
      url,
    ],
    180_000,
  );
  const file = readdirSync(directory).find((name) => name.startsWith(`section-${clip.id}.`));
  if (!file) throw new Error(`Não foi possível baixar o trecho ${clip.id}.`);
  return join(directory, file);
}

function dimensions(settings: ClipSettings, demo = false) {
  if (demo) {
    if (settings.aspectRatio === "1:1") return { width: 360, height: 360 };
    if (settings.aspectRatio === "16:9") return { width: 480, height: 270 };
    return { width: 360, height: 640 };
  }
  const fullHd = settings.quality === "1080p";
  if (settings.aspectRatio === "1:1") return { width: fullHd ? 1080 : 720, height: fullHd ? 1080 : 720 };
  if (settings.aspectRatio === "16:9") return { width: fullHd ? 1920 : 1280, height: fullHd ? 1080 : 720 };
  return { width: fullHd ? 1080 : 720, height: fullHd ? 1920 : 1280 };
}

function escapeDrawtext(value: string) {
  return value
    .replace(/\\/g, "\\\\")
    .replace(/'/g, "\\'")
    .replace(/:/g, "\\:")
    .replace(/%/g, "\\%")
    .replace(/,/g, "\\,")
    .replace(/\[/g, "\\[")
    .replace(/\]/g, "\\]")
    .replace(/[\r\n]+/g, " ");
}

function captionFilter(clip: ClipPlan, settings: ClipSettings, demo = false) {
  if (!settings.captions && !settings.hookTitle) return [];
  const { width, height } = dimensions(settings, demo);
  const filters: string[] = [];
  const style = settings.captionStyle;
  const color = style === "neon" ? "0x00f5d4" : style === "mrbeast" ? "0xffe66d" : "white";
  const boxColor = style === "minimal" ? "black@0.15" : "black@0.55";
  const fontSize = Math.round((settings.captionSize / 58) * (width / 7.5));
  const caption = (clip.caption || "").slice(0, 90);
  if (settings.captions && caption) {
    const y = settings.captionPosition === "top" ? "70" : settings.captionPosition === "middle" ? `(h-text_h)/2` : "h-text_h-70";
    filters.push(
      `drawtext=text='${escapeDrawtext(caption)}':fontcolor=${color}:fontsize=${fontSize}:box=1:boxcolor=${boxColor}:boxborderw=10:x=(w-text_w)/2:y=${y}`,
    );
  }
  if (settings.hookTitle) {
    const hook = (settings.hookText || clip.title).slice(0, 65);
    filters.push(
      `drawtext=text='${escapeDrawtext(hook)}':fontcolor=white:fontsize=${Math.max(18, Math.round(fontSize * 0.62))}:box=1:boxcolor=black@0.45:boxborderw=9:x=(w-text_w)/2:y=28:enable='between(t,0,4)'`,
    );
  }
  // Keep the dimensions referenced in this filter builder explicit; this also
  // documents the safe area used by all caption styles.
  void width;
  void height;
  return filters;
}

function videoFilter(clip: ClipPlan, settings: ClipSettings, demo = false) {
  const { width, height } = dimensions(settings, demo);
  const filters: string[] = [];
  if (settings.framing === "full" || settings.framing === "landscape") {
    filters.push(
      `scale=${width}:${height}:force_original_aspect_ratio=decrease,pad=${width}:${height}:(ow-iw)/2:(oh-ih)/2:color=0x111827`,
    );
  } else {
    filters.push(`scale=${width}:${height}:force_original_aspect_ratio=increase,crop=${width}:${height}`);
  }
  if (settings.editStyle !== "off") {
    const contrast = settings.editStyle === "max" ? 1.14 : settings.editStyle === "strong" ? 1.09 : 1.04;
    const saturation = settings.editStyle === "max" ? 1.18 : 1.08;
    filters.push(`eq=contrast=${contrast}:saturation=${saturation}`);
  }
  if (settings.transitions === "dissolve" || settings.transitions === "zoom") {
    filters.push(`fade=t=in:st=0:d=0.25,fade=t=out:st=${Math.max(0, clip.duration - 0.25)}:d=0.25`);
  }
  filters.push(...captionFilter(clip, settings, demo));
  return filters.join(",");
}

async function renderOne(
  input: string,
  clip: ClipPlan,
  settings: ClipSettings,
  outputDirectory: string,
  alreadySectioned: boolean,
  demo = false,
) {
  const output = join(outputDirectory, `${clip.id}.mp4`);
  const args = ["-y"];
  if (!alreadySectioned) args.push("-ss", String(clip.start), "-t", String(clip.duration));
  args.push("-i", input);
  if (alreadySectioned) args.push("-t", String(clip.duration));
  args.push(
    "-vf",
    videoFilter(clip, settings, demo),
    "-c:v",
    "libx264",
    "-preset",
    "ultrafast",
    "-pix_fmt",
    "yuv420p",
    "-c:a",
    "aac",
    "-movflags",
    "+faststart",
  );
  if (demo) args.push("-b:v", "120k", "-maxrate", "160k", "-bufsize", "320k", "-b:a", "32k");
  args.push(output);
  await runFfmpeg(args, 180_000);
  if (!existsSync(output)) throw new Error(`A renderização do clipe ${clip.id} falhou.`);
  return output;
}

export async function renderAnalysis(
  input: { url?: string; demo?: boolean; analysis?: VideoAnalysis; uploadId?: string },
  settings: ClipSettings,
): Promise<{ analysis: VideoAnalysis; clips: RenderedClip[] }> {
  const demo = Boolean(input.demo || input.url === "demo");
  const upload = input.uploadId ? getUpload(input.uploadId) : null;
  if (input.uploadId && !upload) throw new Error("O arquivo temporário expirou. Envie o vídeo novamente.");
  const analysis = input.analysis || upload?.analysis || (demo ? getDemoAnalysis(settings) : await getYouTubeAnalysis(input.url || "", settings));
  const totalDuration = Number(analysis.duration);
  if (!Number.isFinite(totalDuration) || totalDuration <= 0 || !Array.isArray(analysis.clips)) {
    throw new Error("A análise do vídeo é inválida. Analise a fonte novamente.");
  }
  const safeAnalysis: VideoAnalysis = {
    ...analysis,
    duration: totalDuration,
    clips: analysis.clips.map((clip, index) => {
      const requestedStart = Number(clip.start);
      const requestedEnd = Number(clip.end);
      const requestedDuration = Number(clip.duration);
      const start = clamp(
        Number.isFinite(requestedStart) ? requestedStart : 0,
        0,
        Math.max(0, totalDuration - 0.1),
      );
      const fallbackDuration = Number.isFinite(requestedEnd) && requestedEnd > start
        ? requestedEnd - start
        : 30;
      const duration = clamp(
        Number.isFinite(requestedDuration) && requestedDuration > 0 ? requestedDuration : fallbackDuration,
        0.1,
        Math.max(0.1, totalDuration - start),
      );
      const end = Math.min(totalDuration, start + duration);
      return { ...clip, id: clip.id || `clip-${index + 1}`, start, end, duration: end - start };
    }).filter((clip) => clip.end > clip.start),
  };
  if (!safeAnalysis.clips.length) {
    throw new Error("Selecione pelo menos um clipe com duração válida.");
  }

  const root = join(tmpdir(), `vr-clip-${randomUUID()}`);
  const sourceDirectory = join(root, "source");
  const outputDirectory = join(root, "output");
  mkdirSync(sourceDirectory, { recursive: true });
  mkdirSync(outputDirectory, { recursive: true });

  let fullSource: string | null = null;
  const sectionSources = new Map<string, string>();
  if (upload) {
    fullSource = upload.path;
  } else if (demo) {
    fullSource = await makeDemoSource(sourceDirectory);
  } else if (analysis.duration <= 600) {
    fullSource = await downloadFullSource(analysis.url, sourceDirectory);
  } else {
    // Long videos are clipped by section to avoid downloading the entire file.
    for (const clip of safeAnalysis.clips) {
      sectionSources.set(clip.id, await downloadSection(analysis.url, sourceDirectory, clip));
    }
  }

  const clips: RenderedClip[] = [];
  let inlineBudget = 2_800_000;
  for (const clip of safeAnalysis.clips) {
    const section = sectionSources.get(clip.id);
    const input = section || fullSource;
    if (!input) throw new Error("Nenhum arquivo de origem foi encontrado.");
    const output = await renderOne(input, clip, settings, outputDirectory, Boolean(section), demo);
    const mediaId = saveMedia(output);
    // Small prototype renders are self-contained, so they also work when the
    // Vercel media route is handled by a different serverless instance.
    const outputSize = statSync(output).size;
    const inline = outputSize <= inlineBudget;
    if (inline) inlineBudget -= outputSize;
    const videoUrl = inline ? `data:video/mp4;base64,${readFileSync(output).toString("base64")}` : `/api/media/${mediaId}`;
    clips.push({
      ...clip,
      mediaId,
      videoUrl,
      downloadUrl: inline ? "" : `/api/media/${mediaId}?download=1`,
    });
  }

  // Source downloads are no longer needed; rendered files remain available to
  // the media route for the current serverless instance.
  if (fullSource && !upload) rmSync(fullSource, { force: true });
  return { analysis: safeAnalysis, clips };
}
