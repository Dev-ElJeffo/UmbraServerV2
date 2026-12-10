#!/usr/bin/env bash
# firewall_ufw.sh — firewall da VPS de pré-alpha (Ubuntu/Debian com ufw).
# Para fora só ficam SSH (com limite de tentativas), HTTP (redirect/ACME) e HTTPS.
# MySQL (3306), zone (8082+), admin (9100+) e gateway/auth/world NUNCA ficam expostos:
# a zone é alcançada só pelo Caddy (WSS em 443) e o admin por túnel SSH.
#
# Uso: sudo bash firewall_ufw.sh
set -euo pipefail

ufw --force reset
ufw default deny incoming
ufw default allow outgoing

ufw limit 22/tcp comment 'SSH (so chave; ver PLANO_PRE_ALPHA_ONLINE.md)'
ufw allow 80/tcp comment 'HTTP (ACME + redirect para HTTPS)'
ufw allow 443/tcp comment 'HTTPS API + WSS zone (Caddy)'

ufw --force enable
ufw status verbose

echo
echo "Confira também: MySQL com bind-address = 127.0.0.1 (/etc/mysql/mysql.conf.d/mysqld.cnf)"
echo "e zone.bind_address = 127.0.0.1 no /etc/umbra/server.json."
