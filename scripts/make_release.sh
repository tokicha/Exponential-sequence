#!/usr/bin/env bash
# Build the standalone release zip from COMMITTED files only (git archive): no .git/, build/, caches or local output.
#   bash scripts/make_release.sh            -> dist/Exponential-sequence-<version>.zip (+ .sha256)
#   bash scripts/make_release.sh --test     -> also unpack the zip in a temp folder and run all test suites there
set -euo pipefail
cd "$(dirname "$0")/.."
fail() { echo "release check failed: $*" >&2; exit 1; }

[ -z "$(git status --porcelain)" ] || fail "uncommitted changes (commit or stash first; the zip contains committed files only)"

# 1. one version everywhere
v_py=$(sed -n 's/^version = "\(.*\)"/\1/p' python/pyproject.toml)
declare -A V=(
  [python/pyproject.toml]=$v_py
  [python/__init__]=$(sed -n 's/^__version__ = "\(.*\)"/\1/p' python/src/exponential_sequence/__init__.py)
  [python/menu.py]=$(sed -n 's/^VERSION = "\(.*\)"/\1/p' python/src/exponential_sequence/menu.py)
  [js/package.json]=$(sed -n 's/.*"version": "\(.*\)".*/\1/p' js/package.json | head -1)
  [CMakeLists.txt]=$(sed -n 's/^project(.* VERSION \([0-9.]*\) .*/\1/p' CMakeLists.txt)
  [cpp/src/menu.cpp]=$(sed -n 's/^#define EXPSEQ_VERSION "\(.*\)"/\1/p' cpp/src/menu.cpp)
)
for f in "${!V[@]}"; do [ "${V[$f]}" = "$v_py" ] || fail "version mismatch: $f has '${V[$f]}', pyproject has '$v_py'"; done

# 2. every package folder ships the license
for d in python js; do cmp -s LICENSE "$d/LICENSE" || fail "$d/LICENSE differs from LICENSE (copy it: cp LICENSE $d/LICENSE)"; done

# 3. build the archive
name="Exponential-sequence-$v_py"
mkdir -p dist
zip="dist/$name.zip"
git archive --format=zip --prefix="$name/" -o "$zip" HEAD
( cd dist && sha256sum "$name.zip" > "$name.zip.sha256" )

# 4. the archive must be clean and complete
listing=$(unzip -Z1 "$zip")
if echo "$listing" | grep -Eq '(^|/)(\.git|build|dist|results|node_modules|__pycache__|numbers_output)(/|$)|\.pyc$|\.egg-info'; then
  fail "archive contains clutter"; fi
for must in LICENSE README.md vectors/golden.tsv python/LICENSE js/LICENSE cpp/include/expseq/expseq.hpp; do
  echo "$listing" | grep -qx "$name/$must" || fail "archive is missing $must"; done
echo "built $zip ($(echo "$listing" | grep -vc '/$') files)"; cat "dist/$name.zip.sha256"

# 5. optional: prove it works standalone
if [ "${1:-}" = "--test" ]; then
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  unzip -q "$zip" -d "$tmp"; cd "$tmp/$name"
  ( cd python && PYTHONPATH=src python3 -m unittest discover -s tests )
  ( cd js && npm test --silent )
  c++ -std=c++17 -O2 -Wall -Wextra -Icpp/include cpp/tests/test_golden.cpp -o "$tmp/test_golden"
  "$tmp/test_golden" vectors/golden.tsv
  echo "standalone archive: all suites pass"
fi
