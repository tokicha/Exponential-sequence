#!/usr/bin/env bash
# Serve the geometry canvas so a phone/PC browser can open it:  bash scripts/serve_geometry.sh [port]
set -euo pipefail
cd "$(dirname "$0")/../web"
PORT="${1:-8080}"
PY=python3; command -v python3 >/dev/null 2>&1 || PY=python
echo "2D (offline, no libraries):  http://localhost:$PORT/geometry.html"
echo "3D (three.js):              http://localhost:$PORT/geometry3d.html"
echo "Stop with Ctrl-C."
exec "$PY" -m http.server "$PORT" --bind 127.0.0.1
