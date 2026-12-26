#!/usr/bin/env bash
# Exporta os símbolos estáticos da interface. Não gera ou instala um APK.
set -euo pipefail
cd "$(dirname "$0")/.."
out=app/src/main/res/drawable-nodpi
for src in tools/vectors/*.svg; do
  name=$(basename "$src" .svg)
  case "$name" in
     mark) width=432 ;;
     icon) width=192 ;;
     banner) width=320 ;;
     *) width=192 ;;
  esac
  inkscape "$src" --export-width="$width" --export-filename="$out/$name.png" >/dev/null
done
