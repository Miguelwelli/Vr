#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
g++ -O3 -std=c++17 tools/sky.cpp -o "$w/sky"
for i in 0 1 2 3; do
  "$w/sky" "$i" | ffmpeg -loglevel error -f rawvideo -pix_fmt rgb24 -s 1440x810 -i - -c:v libwebp -quality 91 -y "app/src/main/res/drawable-nodpi/sky$i.webp"
done
