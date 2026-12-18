import { randomUUID } from "node:crypto";

type StoredMedia = {
  path: string;
  expiresAt: number;
};

const globalStore = globalThis as unknown as {
  __vrMediaStore?: Map<string, StoredMedia>;
};

const media = globalStore.__vrMediaStore || new Map<string, StoredMedia>();
globalStore.__vrMediaStore = media;

export function saveMedia(path: string) {
  const id = randomUUID();
  media.set(id, { path, expiresAt: Date.now() + 60 * 60 * 1000 });
  if (media.size > 100) {
    const oldest = media.keys().next().value;
    if (oldest) media.delete(oldest);
  }
  return id;
}

export function getMedia(id: string) {
  const item = media.get(id);
  if (!item) return null;
  if (item.expiresAt < Date.now()) {
    media.delete(id);
    return null;
  }
  return item;
}
