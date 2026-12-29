#!/usr/bin/env bash
# Download three.js r128 next to the pages so web/geometry3d.html works offline (when served).
#   bash scripts/get_three.sh            then:   bash scripts/serve_geometry.sh
# THREE_URL can override the source (for mirrors).
set -euo pipefail
cd "$(dirname "$0")/../web"
URL="${THREE_URL:-https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js}"
echo "Downloading $URL ..."
if ! curl -fL --retry 2 -o three.min.js.tmp "$URL"; then
  rm -f three.min.js.tmp
  echo "Download failed. Check your internet connection and run this again." >&2
  exit 1
fi
SIZE=$(wc -c < three.min.js.tmp)
if [ "$SIZE" -lt 300000 ] || ! grep -q "REVISION" three.min.js.tmp; then
  rm -f three.min.js.tmp
  echo "The downloaded file does not look like three.js ($SIZE bytes). Nothing was changed." >&2
  exit 1
fi
mv three.min.js.tmp three.min.js
echo "Saved web/three.min.js ($SIZE bytes)."
echo "Now run:  bash scripts/serve_geometry.sh   and open http://localhost:8080/geometry3d.html"
