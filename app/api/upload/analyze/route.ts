import { NextResponse } from "next/server";
import { DEFAULT_SETTINGS, type ClipSettings, type VideoAnalysis } from "@/lib/types";
import { buildClipPlan } from "@/lib/clips";
import { runFfmpeg } from "@/lib/server/media";
import { saveUploadAsync, updateUploadAnalysis } from "@/lib/server/uploads";

export const runtime = "nodejs";
export const maxDuration = 300;

async function probeDuration(path: string) {
  try {
    await runFfmpeg(["-i", path], 15_000);
  } catch (error) {
    const message = error instanceof Error ? error.message : String(error);
    const match = message.match(/Duration:\s*(\d+):(\d+):(\d+(?:\.\d+)?)/);
    if (match) return Number(match[1]) * 3600 + Number(match[2]) * 60 + Number(match[3]);
    throw new Error("Não foi possível ler a duração deste arquivo. Use um vídeo MP4, MOV ou WebM válido.");
  }
  throw new Error("Não foi possível ler a duração deste arquivo.");
}

export async function POST(request: Request) {
  try {
    const form = await request.formData();
    const file = form.get("file");
    if (!file || typeof file === "string") return NextResponse.json({ error: "Selecione um vídeo para enviar." }, { status: 400 });
    if (file.size > 500 * 1024 * 1024) return NextResponse.json({ error: "O arquivo excede o limite de 500 MB deste protótipo." }, { status: 413 });
    let settings: ClipSettings = DEFAULT_SETTINGS;
    try { settings = { ...DEFAULT_SETTINGS, ...JSON.parse(String(form.get("settings") || "{}")) }; } catch { /* use defaults */ }
    const { id, path } = await saveUploadAsync(file);
    const duration = await probeDuration(path);
    if (duration < 5) return NextResponse.json({ error: "O vídeo precisa ter pelo menos 5 segundos." }, { status: 400 });
    const base = {
      id,
      title: file.name.replace(/\.[^.]+$/, ""),
      channel: "Upload local",
      duration,
      thumbnail: "",
      url: `upload:${id}`,
    };
    const analysis: VideoAnalysis = {
      ...base,
      clips: buildClipPlan({ ...base, captionCues: [] }, settings),
      selectionMethod: "heuristic",
    };
    updateUploadAnalysis(id, analysis);
    return NextResponse.json({ analysis, uploadId: id });
  } catch (error) {
    const message = error instanceof Error ? error.message : "Não foi possível ler o arquivo.";
    return NextResponse.json({ error: message, detail: message }, { status: 400 });
  }
}
