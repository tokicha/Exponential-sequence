#!/data/data/com.termux/files/usr/bin/env bash
# One-shot Termux setup + full verification.  Usage: bash scripts/termux_setup.sh [--boost]
set -euo pipefail
cd "$(dirname "$0")/.."
pkg update -y
pkg install -y python clang cmake make nodejs git
[ "${1:-}" = "--boost" ] && pkg install -y libboost || true
echo "== versions =="; python --version; clang++ --version | head -1; cmake --version | head -1; node --version

echo "== Python tests =="
(cd python && PYTHONPATH=src python -m unittest discover -s tests)
echo "== C++ build + tests =="
if [ "${1:-}" = "--boost" ]; then OPT=-DEXPSEQ_USE_BOOST=ON; else OPT=-DEXPSEQ_USE_BOOST=OFF; fi
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release "$OPT"
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
echo "== JS tests =="
(cd js && npm test)
echo "All good. Try: ./build/expseq sum 5   |   bash scripts/bench_all.sh"
