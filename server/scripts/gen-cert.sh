#!/bin/sh
# Self-signed certificate for the test server (HTTPS=1). For a browser on the same LAN only.
set -e
cd "$(dirname "$0")/.."
mkdir -p certs
IP=$(ipconfig getifaddr en0 2>/dev/null || hostname -I 2>/dev/null | cut -d' ' -f1 || true)
SAN="DNS:localhost,IP:127.0.0.1"
[ -n "$IP" ] && SAN="$SAN,IP:$IP"
openssl req -x509 -newkey rsa:2048 -nodes -days 365 -keyout certs/server.key -out certs/server.crt \
  -subj "/CN=rec-test-server" -addext "subjectAltName=$SAN"
echo "Wrote certs/server.key and certs/server.crt for $SAN"
