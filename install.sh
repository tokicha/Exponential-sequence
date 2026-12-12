#!/usr/bin/env bash
# Exponential-sequence installer (Termux or Linux).
#   bash install.sh                 install the commands `numbers` (menu) and `expseq` (command line)
#   bash install.sh --prefix DIR    install into DIR instead
#   bash install.sh --uninstall     remove them
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN=""
UNINSTALL=0
while [ $# -gt 0 ]; do
  case "$1" in
    --prefix) BIN="${2:?--prefix needs a folder}"; shift 2 ;;
    --uninstall) UNINSTALL=1; shift ;;
    -h|--help) sed -n '2,5p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) echo "unknown option: $1 (try --help)" >&2; exit 2 ;;
  esac
done

if [ -z "$BIN" ]; then
  if [ -n "${PREFIX:-}" ] && [ -d /data/data/com.termux/files/usr/bin ]; then
    BIN="$PREFIX/bin"                 # Termux
  else
    BIN="$HOME/.local/bin"            # normal Linux/macOS user install
  fi
fi

if [ "$UNINSTALL" = 1 ]; then
  rm -f "$BIN/numbers" "$BIN/expseq"
  echo "Removed numbers and expseq from $BIN"
  exit 0
fi

CXX="${CXX:-}"
if [ -z "$CXX" ]; then
  for c in c++ clang++ g++; do
    if command -v "$c" >/dev/null 2>&1; then CXX="$c"; break; fi
  done
fi
if [ -z "$CXX" ]; then
  if command -v pkg >/dev/null 2>&1; then
    echo "Installing the C++ compiler (clang)..."
    pkg install -y clang
    CXX=clang++
  else
    echo "No C++ compiler found. Install g++ or clang++ and run this again." >&2
    exit 1
  fi
fi

mkdir -p "$BIN"
echo "Building with $CXX (takes under a minute)..."
FLAGS="-std=c++17 -O2 -I$HERE/cpp/include"
"$CXX" $FLAGS "$HERE/cpp/src/menu.cpp" -o "$BIN/numbers"
"$CXX" $FLAGS "$HERE/cpp/src/main.cpp" -o "$BIN/expseq"

# Self-test with known answers before declaring success
if [ "$("$BIN/expseq" sum 5)" != "67725" ] || \
   [ "$("$BIN/expseq" -M 37 -B 3 -A 7 term 22)" != "11729463145748964147" ]; then
  echo "Self-test FAILED - the build is not producing correct numbers." >&2
  exit 1
fi

echo "Installed into $BIN (self-test passed)."
case ":$PATH:" in
  *":$BIN:"*) ;;
  *) echo "Note: $BIN is not on your PATH. Run:  export PATH=\"$BIN:\$PATH\"" ;;
esac
echo "Start the menu with:   numbers"
echo "Saved files go to:     ~/numbers_output"
