@echo off
REM Atalho: run.bat run --dry-run   (usa o venv se existir)
if exist ".venv\Scripts\python.exe" (
  ".venv\Scripts\python.exe" -m safuel %*
) else (
  python -m safuel %*
)
