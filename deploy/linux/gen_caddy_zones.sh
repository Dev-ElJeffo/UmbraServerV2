#!/bin/sh
# gen_caddy_zones.sh — gera /etc/caddy/umbra_zones.caddy a partir de game_servers (um bloco por canal).
# A URL pública de cada canal é wss://<domínio>/z/<server_id> (zone.public_url_template = "wss://<domínio>/z/{server_id}").
#
# Uso (na VPS, com o cliente mysql configurado em ~/.my.cnf, sem senha na linha de comando):
#   sudo -u umbra ./gen_caddy_zones.sh > /tmp/umbra_zones.caddy
#   sudo install -m 644 /tmp/umbra_zones.caddy /etc/caddy/umbra_zones.caddy && sudo systemctl reload caddy
# No Caddyfile, dentro do bloco do domínio:  import /etc/caddy/umbra_zones.caddy
#
# Rodar de novo sempre que um canal for criado ou mudar de host/porta.
set -eu

DB="${UMBRA_DB:-umbra_eternum}"

echo "# Gerado por gen_caddy_zones.sh em $(date -u +%Y-%m-%dT%H:%M:%SZ). Não editar à mão."
mysql --batch --skip-column-names "$DB" -e \
  "SELECT server_id, map_id, channel_no, internal_host, ws_port FROM game_servers
    WHERE enabled = 1 AND ws_port > 0 ORDER BY map_id, channel_no" |
while IFS="$(printf '\t')" read -r SID MAP CHANNEL HOST PORT; do
  case "$SID$PORT" in *[!0-9]*) continue ;; esac
  case "$HOST" in ''|*[!A-Za-z0-9.:-]*) continue ;; esac
  cat <<BLOCK

# Mapa $MAP, canal $CHANNEL
@z$SID path /z/$SID /z/$SID/*
handle @z$SID {
	reverse_proxy $HOST:$PORT
}
BLOCK
done
