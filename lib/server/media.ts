import { spawn } from "node:child_process";
import { copyFileSync, chmodSync, mkdirSync } from "node:fs";
import { createRequire } from "node:module";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { resolveBinary } from "@involvex/yt-dlp";

const nodeRequire = createRequire(import.meta.url);
const ffmpegInstaller = nodeRequire("@ffmpeg-installer/ffmpeg") as { path: string };
let nativeYtDlpPath: string | null = null;
try {
  const nativeBinaryRequest = ["@involvex", "yt-dlp-binary-linux-x64", "yt-dlp"].join("/");
  nativeYtDlpPath = eval("nodeRequire").resolve(nativeBinaryRequest);
} catch {
  // Other platforms use the platform resolver below.
}

let ytDlpCommand: { command: string; prefix: string[] } | undefined;

function getYtDlpCommand() {
  if (ytDlpCommand) return ytDlpCommand;
  const resolved = nativeYtDlpPath
    ? { path: nativeYtDlpPath, needsPython: false }
    : resolveBinary();
  if (resolved.needsPython) {
    ytDlpCommand = { command: "python3", prefix: [resolved.path] };
    return ytDlpCommand;
  }
  try {
    // Some npm registries preserve the binary as a non-executable file. Fix the
    // local install without ever passing a URL through a shell.
    chmodSync(resolved.path, 0o755);
    ytDlpCommand = { command: resolved.path, prefix: [] };
  } catch {
    // A read-only serverless filesystem can still execute a copy in /tmp.
    const directory = join(tmpdir(), "vr-clip-tools");
    mkdirSync(directory, { recursive: true });
    const copy = join(directory, "yt-dlp");
    copyFileSync(resolved.path, copy);
    chmodSync(copy, 0o755);
    ytDlpCommand = { command: copy, prefix: [] };
  }
  return ytDlpCommand;
}

export function getFfmpegPath() {
  const directory = join(tmpdir(), "vr-clip-tools");
  try {
    // Some package managers skip install scripts during serverless builds.
    // Keep the bundled executable usable without relying on its postinstall.
    chmodSync(ffmpegInstaller.path, 0o755);
    return ffmpegInstaller.path;
  } catch {
    // Lambda filesystems can be read-only; /tmp is writable at runtime.
    mkdirSync(directory, { recursive: true });
    const copy = join(directory, "ffmpeg");
    copyFileSync(ffmpegInstaller.path, copy);
    chmodSync(copy, 0o755);
    return copy;
  }
}

type RunOptions = {
  timeout?: number;
  maxOutput?: number;
};

export function runProcess(
  command: string,
  args: string[],
  options: RunOptions = {},
): Promise<{ stdout: string; stderr: string }> {
  const timeout = options.timeout ?? 120_000;
  const maxOutput = options.maxOutput ?? 16 * 1024 * 1024;
  return new Promise((resolve, reject) => {
    const child = spawn(command, args, {
      shell: false,
      windowsHide: true,
      stdio: ["ignore", "pipe", "pipe"],
    });
    let stdout = "";
    let stderr = "";
    let settled = false;
    const timer = setTimeout(() => {
      if (settled) return;
      settled = true;
      child.kill("SIGKILL");
      reject(new Error(`O processo excedeu o tempo limite de ${Math.round(timeout / 1000)} segundos.`));
    }, timeout);

    const append = (current: string, chunk: Buffer) => {
      if (current.length >= maxOutput) return current;
      return (current + chunk.toString()).slice(0, maxOutput);
    };
    child.stdout.on("data", (chunk: Buffer) => {
      stdout = append(stdout, chunk);
    });
    child.stderr.on("data", (chunk: Buffer) => {
      stderr = append(stderr, chunk);
    });
    child.on("error", (error) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      reject(error);
    });
    child.on("close", (code) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      if (code === 0) resolve({ stdout, stderr });
      else reject(new Error(stderr.trim() || `O processo terminou com código ${code}.`));
    });
  });
}

export async function runYtDlp(args: string[], timeout = 120_000) {
  const { command, prefix } = getYtDlpCommand();
  return runProcess(command, [...prefix, ...args], { timeout, maxOutput: 32 * 1024 * 1024 });
}

export async function runFfmpeg(args: string[], timeout = 180_000) {
  return runProcess(getFfmpegPath(), args, { timeout, maxOutput: 8 * 1024 * 1024 });
}

export function friendlyMediaError(error: unknown) {
  const message = error instanceof Error ? error.message : String(error);
  const lower = message.toLowerCase();
  if (lower.includes("sign in") || lower.includes("captcha") || lower.includes("bot")) {
    return "O YouTube não liberou a leitura deste vídeo. Tente outro link ou use a demonstração.";
  }
  if (lower.includes("timeout") || lower.includes("tempo limite")) {
    return "O processamento demorou mais que o esperado. Tente um vídeo mais curto.";
  }
  if (lower.includes("ffmpeg") || lower.includes("encoder")) {
    return "O processador de vídeo não está disponível neste ambiente.";
  }
  return "Não foi possível processar este vídeo. Confira o link e tente novamente.";
}
