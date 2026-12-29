#!/usr/bin/env sh
# Atalho: ./run.sh run --dry-run   (usa o venv se existir)
if [ -x ".venv/bin/python" ]; then PY=".venv/bin/python"; else PY="python3"; fi
exec "$PY" -m safuel "$@"
