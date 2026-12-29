#!/usr/bin/env bash
# Run the same benchmark in Python, C++ and JS, verify checksums agree, print a table.
# Override with env vars:  N=1000,10000 M=3 B=45 A=5 REPEATS=5 LOOP_LIMIT=20000 CXX=clang++
set -euo pipefail
cd "$(dirname "$0")/.."
N=${N:-1000,10000,100000}; M=${M:-3}; B=${B:-45}; A=${A:-5}
REPEATS=${REPEATS:-5}; LOOP_LIMIT=${LOOP_LIMIT:-20000}
CXX=${CXX:-c++}
ARGS=(--n "$N" --m "$M" --b "$B" --a "$A" --repeats "$REPEATS" --loop-limit "$LOOP_LIMIT")

mkdir -p build results
OUT=results/bench.tsv; : > "$OUT"

echo ">> python" >&2
PYTHONPATH=python/src python3 -m exponential_sequence.bench "${ARGS[@]}" >> "$OUT"
if command -v "$CXX" >/dev/null; then
  echo ">> c++ ($CXX)" >&2
  "$CXX" -std=c++17 -O3 -Icpp/include cpp/bench/bench.cpp -o build/bench
  ./build/bench "${ARGS[@]}" >> "$OUT"
else echo "!! no C++ compiler, skipping" >&2; fi
if command -v node >/dev/null; then
  echo ">> js (node)" >&2
  node js/bench/bench.js "${ARGS[@]}" >> "$OUT"
else echo "!! node not found, skipping" >&2; fi

python3 scripts/report.py "$OUT"
