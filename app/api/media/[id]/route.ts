import { readFile } from "node:fs/promises";
import { getMedia } from "@/lib/server/store";

export const runtime = "nodejs";

export async function GET(request: Request, { params }: { params: Promise<{ id: string }> }) {
  const { id } = await params;
  const item = getMedia(id);
  if (!item) return new Response("Arquivo expirado. Gere os clipes novamente.", { status: 404 });
  try {
    const data = await readFile(item.path);
    const download = new URL(request.url).searchParams.get("download") === "1";
    return new Response(new Uint8Array(data), {
      headers: {
        "Content-Type": "video/mp4",
        "Content-Length": String(data.byteLength),
        "Cache-Control": "private, max-age=3600",
        ...(download ? { "Content-Disposition": `attachment; filename="vr-clip-${id.slice(0, 8)}.mp4"` } : {}),
      },
    });
  } catch {
    return new Response("O arquivo temporário não está mais disponível.", { status: 404 });
  }
}
