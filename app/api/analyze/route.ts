import { NextResponse } from "next/server";
import { DEFAULT_SETTINGS, type ClipSettings } from "@/lib/types";
import { getDemoAnalysis, getYouTubeAnalysis } from "@/lib/server/analysis";
import { friendlyMediaError } from "@/lib/server/media";

export const runtime = "nodejs";
export const maxDuration = 300;

export async function POST(request: Request) {
  try {
    const body = await request.json();
    const settings: ClipSettings = { ...DEFAULT_SETTINGS, ...(body.settings || {}) };
    const analysis = body.demo
      ? getDemoAnalysis(settings)
      : await getYouTubeAnalysis(String(body.url || ""), settings);
    return NextResponse.json({ analysis });
  } catch (error) {
    const message = error instanceof Error ? error.message : "Não foi possível analisar o vídeo.";
    const isInputError = message.includes("link válido") || message.includes("meta") || message.includes("curto");
    return NextResponse.json(
      { error: isInputError ? message : friendlyMediaError(error), detail: message },
      { status: isInputError ? 400 : 502 },
    );
  }
}
