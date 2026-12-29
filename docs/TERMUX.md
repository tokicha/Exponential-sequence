# Termux manual: build, test and use on Android

Works on aarch64/arm Termux (install from F-Droid or GitHub, not the outdated Play Store build).

## 1. Setup (once)
```bash
pkg update && pkg upgrade -y
pkg install -y git python clang cmake make nodejs
# optional, for the Boost backend:  pkg install -y libboost
termux-setup-storage          # optional: lets you copy files to /sdcard
```
Keep the project in `$HOME` (e.g. `~/Exponential-sequence`), **not** `/sdcard`: shared storage cannot hold
executables or symlinks, so builds fail there.

## 2. Get the code
```bash
git clone <your-repo-url> ~/Exponential-sequence    # or unzip the archive:  unzip Exponential-sequence.zip -d ~
cd ~/Exponential-sequence
```

## 3. One command: install tools, build, run all tests
```bash
bash scripts/termux_setup.sh            # built-in big integer
bash scripts/termux_setup.sh --boost    # Boost.Multiprecision backend
```
Expected ending: `golden vectors checked: 961, failures: 0`, Python `OK`, JS `# fail 0`.

## 4. Or step by step
```bash
# Python (no dependencies)
cd python && PYTHONPATH=src python -m unittest discover -s tests -v && cd ..
# C++
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j4
ctest --test-dir build --output-on-failure
# No cmake? compile directly:
clang++ -std=c++17 -O3 -Icpp/include cpp/src/main.cpp -o build/expseq
# JavaScript
cd js && npm test && cd ..
```

## 5. Using it
```bash
./build/expseq sum 5                 # 67725      (default M=3, B=45, A=5)
./build/expseq term 5                # 50625
./build/expseq index 50625           # 5     ("none" if not a term)
./build/expseq -M 4 -B 7 -A 3 seq 8  # custom parameters, first 8 terms
python -m exponential_sequence -M 3 sum 100      # with PYTHONPATH=python/src, or after: pip install -e python
node js/bin/expseq.js sum 100
```
Python:
```python
import sys; sys.set_int_max_str_digits(0)      # only needed for > 4300-digit text
from exponential_sequence import prefix_sum
print(len(str(prefix_sum(10**5, 3))))
```
Save big output to a file instead of the screen: `./build/expseq sum 1000000 > sum.txt`
(`wc -c sum.txt` gives the digit count).

### Menu program
```bash
./build/expseq_menu        # or: c++ -std=c++17 -O2 -Icpp/include cpp/src/menu.cpp -o menu && ./menu
```
Type a number and press Enter. Enter on its own goes back; Ctrl-D or `0` exits.

## 6. Benchmark all three languages
```bash
bash scripts/bench_all.sh                              # N=1000,10000,100000
N=1000,10000 REPEATS=3 bash scripts/bench_all.sh       # lighter
CXX=clang++ M=4 bash scripts/bench_all.sh              # other params
```
Prints one table (ms per language) and `OK <checksum>` per row; any `MISMATCH` means an implementation is wrong.
Run `termux-wake-lock` first for long runs so Android does not suspend Termux.

## 7. Package and publish (optional)
```bash
pip install build twine
python -m build python           # dist/*.whl and *.tar.gz
twine upload python/dist/*       # needs a PyPI account/token
cd js && npm publish             # needs an npm account
```

## 8. Troubleshooting
| symptom | fix |
|---|---|
| `cmake: command not found` | `pkg install cmake` (or use the direct `clang++` line) |
| build errors under `/sdcard` | move the project to `$HOME` |
| `Exceeds the limit (4300 digits)` in Python | `sys.set_int_max_str_digits(0)` |
| C++ is slow for N > 10^6 | schoolbook multiply; use `--boost` build or Python/Node (faster multiply) |
| killed / out of memory at huge N | the result has ~1.65*N/M digits; lower N |
| Docker | not available inside Termux; use GitHub Actions or a PC for the Docker build |
