#!/bin/sh
# umbra-zone-start.sh — chamado pelo umbra-zone@.service com a instância "<mapa>-<canal>" (ou só "<mapa>").
# Exemplo: umbra-zone-start.sh 1-2  =>  zone_server --map 1 --channel 2
set -eu

INSTANCE="${1:-}"
case "$INSTANCE" in
  *-*) MAP="${INSTANCE%%-*}"; CHANNEL="${INSTANCE##*-}" ;;
  *)   MAP="$INSTANCE"; CHANNEL=1 ;;
esac

case "$MAP" in ''|*[!0-9]*) echo "umbra-zone-start: mapa inválido '$INSTANCE'" >&2; exit 2 ;; esac
case "$CHANNEL" in ''|*[!0-9]*) echo "umbra-zone-start: canal inválido '$INSTANCE'" >&2; exit 2 ;; esac

exec /opt/umbra/bin/zone_server --map "$MAP" --channel "$CHANNEL"
