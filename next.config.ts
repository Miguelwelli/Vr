import type { NextConfig } from "next";

const nextConfig: NextConfig = {
  serverExternalPackages: [
    "@involvex/yt-dlp",
    "@involvex/yt-dlp-binary-linux-x64",
    "@ffmpeg-installer/ffmpeg",
    "@ffmpeg-installer/linux-x64",
  ],
  eslint: { ignoreDuringBuilds: true },
  outputFileTracingIncludes: {
    "/api/analyze": ["./node_modules/@involvex/yt-dlp-binary-linux-x64/yt-dlp"],
    "/api/clips": ["./node_modules/@involvex/yt-dlp-binary-linux-x64/yt-dlp"],
    "/api/upload/analyze": ["./node_modules/@involvex/yt-dlp-binary-linux-x64/yt-dlp"],
  },
};

export default nextConfig;
