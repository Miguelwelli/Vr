import { NextResponse } from "next/server";
import { getFfmpegPath } from "@/lib/server/media";

export const runtime = "nodejs";

export async function GET() {
  return NextResponse.json({ ok: true, ffmpeg: Boolean(getFfmpegPath()), service: "vr-clip-studio" });
}
