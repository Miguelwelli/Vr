import { NextResponse } from "next/server";
import { DEFAULT_SETTINGS, type ClipSettings } from "@/lib/types";
import { renderAnalysis } from "@/lib/server/clipper";
import { friendlyMediaError } from "@/lib/server/media";
import { saveUploadAsync } from "@/lib/server/uploads";

export const runtime = "nodejs";
export const maxDuration = 300;

export async function POST(request: Request) {
  try {
    const contentType = request.headers.get("content-type") || "";
    let body: any;
    let uploadId: string | undefined;
    if (contentType.includes("multipart/form-data")) {
      const form = await request.formData();
      const file = form.get("file");
      if (!file || typeof file === "string") return NextResponse.json({ error: "Selecione o vídeo novamente para renderizar." }, { status: 400 });
      if (file.size > 500 * 1024 * 1024) return NextResponse.json({ error: "O arquivo excede o limite de 500 MB." }, { status: 413 });
      const uploaded = await saveUploadAsync(file);
      uploadId = uploaded.id;
      body = {
        analysis: JSON.parse(String(form.get("analysis") || "null")),
        settings: JSON.parse(String(form.get("settings") || "{}")),
      };
    } else {
      body = await request.json();
      uploadId = body.uploadId ? String(body.uploadId) : undefined;
    }
    const settings: ClipSettings = { ...DEFAULT_SETTINGS, ...(body.settings || {}) };
    const result = await renderAnalysis(
      { url: String(body.url || ""), demo: Boolean(body.demo), analysis: body.analysis, uploadId },
      settings,
    );
    return NextResponse.json(result);
  } catch (error) {
    const message = error instanceof Error ? error.message : "Não foi possível gerar os clipes.";
    return NextResponse.json(
      { error: friendlyMediaError(error), detail: message },
      { status: 502 },
    );
  }
}
