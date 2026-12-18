import { randomUUID } from "node:crypto";
import { mkdirSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import type { VideoAnalysis } from "../types";

type UploadRecord = {
  path: string;
  name: string;
  analysis: VideoAnalysis | null;
  expiresAt: number;
};

const globalUploads = globalThis as unknown as { __vrUploads?: Map<string, UploadRecord> };
const uploads = globalUploads.__vrUploads || new Map<string, UploadRecord>();
globalUploads.__vrUploads = uploads;

export async function saveUploadAsync(file: File) {
  const id = randomUUID();
  const extension = file.name.split(".").pop()?.replace(/[^a-z0-9]/gi, "").slice(0, 5) || "mp4";
  const directory = join(tmpdir(), "vr-clip-uploads");
  mkdirSync(directory, { recursive: true });
  const path = join(directory, `${id}.${extension}`);
  const data = Buffer.from(await file.arrayBuffer());
  writeFileSync(path, data);
  uploads.set(id, { path, name: file.name, analysis: null, expiresAt: Date.now() + 60 * 60 * 1000 });
  return { id, path };
}

export function updateUploadAnalysis(id: string, analysis: VideoAnalysis) {
  const record = uploads.get(id);
  if (record) record.analysis = analysis;
}

export function getUpload(id: string) {
  const record = uploads.get(id);
  if (!record) return null;
  if (record.expiresAt < Date.now()) {
    uploads.delete(id);
    return null;
  }
  return record;
}
