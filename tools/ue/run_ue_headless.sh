#!/bin/bash
# run_ue_headless.sh — roda um script Python no UE 5.6.1 sem abrir a janela (Git Bash)
# Uso: bash tools/ue/run_ue_headless.sh tools/ue/<script>.py
# Só com o editor fechado: dois editores no mesmo projeto disputam os assets.
# 1ª execução ~5 min (compila shaders); depois ~45 s.
set -u
[ -f "${1:-}" ] || { echo "uso: $0 <script.py>"; exit 1; }
if tasklist | grep -qi UnrealEditor; then
  echo "Editor aberto: feche antes de rodar."
  exit 1
fi
UE_CMD="${UE_CMD:-D:/UE_5.6/Engine/Binaries/Win64/UnrealEditor-Cmd.exe}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd -W)"
SCRIPT="$(cd "$(dirname "$1")" && pwd -W)/$(basename "$1")"
LOG="D:/UmbraArt/logs/ue_headless.log"
mkdir -p "$(dirname "$LOG")"
"$UE_CMD" "$ROOT/UmbraEternumUE/UmbraEternumUE.uproject" -run=pythonscript "-script=$SCRIPT" \
  -unattended -nosplash -nop4 -AllowCommandletRendering -stdout > "$LOG" 2>&1
rc=$?
grep -E "Error:|Failed to compile" "$LOG" | head -20
echo "código de saída $rc; log completo em $LOG"
exit $rc
