# Exponential-sequence

Exact, arbitrary-precision library for **row-block exponential sequences**

    a_k = B^(q+1) * A^(r+1),   q, r = divmod(k-1, M)        (default M=3, B=45, A=5)
    225, 1125, 5625 | 10125, 50625, 253125 | 455625, ...

with three operations, identical in **Python, C++ and JavaScript**:

| operation | what it does | cost |
|---|---|---|
| `term(k)` | k-th term | 2 big powers |
| `prefix_sum(N)` | sum of the first N terms, closed form | O(1) big-number operations |
| `inverse_index(v)` | index of a value, or none | one big power + one big division |

All three also provide **prime tools** for the terms (primality test, primes near a term, next/previous prime).

All three implementations are pinned to one contract, `vectors/golden.tsv` (961 vectors, verified against a brute-force
oracle); see `docs/SPEC.md`. Requirements: Python >= 3.9, Node >= 18, a C++17 compiler. No third-party dependencies
(Boost is optional for C++).

> "O(1)" means a constant number of big-number operations, not constant time: the answer has O(N/M) digits.
> See `docs/MATH.md` for the derivation and honest complexity notes.

## Use as a library

**Python** (`pip install ./python`, or `PYTHONPATH=python/src`)
```python
from exponential_sequence import term, prefix_sum, inverse_index, next_prime, classify

term(5, 3)                # 50625            (term(k, M, B=45, A=5))
prefix_sum(5, 3)          # 67725            exact closed form; prefix_sum(10**6, 3) has ~550k digits
inverse_index(50625, 3)   # 5                None if the value is not a term
next_prime(term(1, 3))    # (2, 227)         (offset, prime): 225 + 2 = 227
classify(2**61 - 1)       # ('prime', None)  'small' | 'prime' | 'probable' | 'composite'
```
Non-integers raise `TypeError`, out-of-range values `ValueError`. Python >= 3.11 limits int/str conversion to 4300 digits;
call `sys.set_int_max_str_digits(0)` before printing huge terms (the CLI already does).

**C++** (header-only, C++17: add `cpp/include` to the include path, or link the CMake target `expseq`)
```cpp
#include "expseq/expseq.hpp"
#include "expseq/primes.hpp"            // optional: prime tools
#include <iostream>

int main() {
  std::cout << expseq::big_to_string(expseq::prefix_sum(5, 3)) << "\n";   // 67725
  auto k = expseq::inverse_index(expseq::big_from_string("50625"), 3);     // std::optional<uint64_t>: 5
  auto p = expseq::next_prime(expseq::term(1, 3));                          // optional<pair<offset, prime>>: (2, 227)
  std::cout << *k << " " << p->first << "\n";
}
```
```cmake
# A) vendored copy
add_subdirectory(Exponential-sequence)                 # or: set(EXPSEQ_BUILD_TESTS OFF) first
target_link_libraries(my_app PRIVATE expseq::expseq)

# B) installed:  cmake -S . -B build && cmake --install build --prefix /some/prefix
find_package(expseq 0.1 REQUIRED)                      # with -DCMAKE_PREFIX_PATH=/some/prefix
target_link_libraries(my_app PRIVATE expseq::expseq)
```
Build with `-DEXPSEQ_USE_BOOST=ON` to use Boost.Multiprecision instead of the built-in big integer (faster for huge values).
Errors are `std::invalid_argument`.

**JavaScript** (Node >= 18, native `BigInt`; results are BigInts)
```js
const { term, prefixSum, inverseIndex, nextPrime, classify } = require('./js/src');   // or require('exponential-sequence') once installed
term(5, 3);              // 50625n
prefixSum(5, 3);         // 67725n
inverseIndex(50625n, 3); // 5n       (null if not a term)
nextPrime(term(1, 3));   // { offset: 2, prime: 227n }
classify(2n ** 61n - 1n) // { kind: 'prime', factor: null }
```
Arguments may be numbers (safe integers), BigInts or decimal strings. Errors are `RangeError` / `TypeError`.

## Build and test

Every suite checks `vectors/golden.tsv`, so passing all three means the three languages agree.
```bash
# Python (golden vectors, brute-force oracles, primes)
cd python && PYTHONPATH=src python3 -m unittest discover -s tests && cd ..
# JavaScript (golden vectors, fast-vs-reference inverse, primes, CLI errors, geometry pages)
cd js && npm test && cd ..
# C++ with CMake
cmake -S . -B build && cmake --build build -j && ctest --test-dir build --output-on-failure
# C++ without CMake
c++ -std=c++17 -O2 -Icpp/include cpp/tests/test_golden.cpp -o test_golden && ./test_golden vectors/golden.tsv
```
Cross-language checks (also run in CI):
```bash
python3 scripts/gen_golden.py && git diff --exit-code vectors/golden.tsv   # vectors are reproducible
python3 scripts/menu_parity.py                                              # C++ menu == Python menu on 50 scripted sessions
bash scripts/bench_all.sh                                                   # same benchmark in all three; checksums must agree
docker build --target test -t expseq:test .                                 # everything in a container
```

## Command line
```bash
bash install.sh                      # installs two commands: `numbers` (menu) and `expseq` (one-line answers)
expseq -M 3 sum 5                    # 67725
expseq index 50625                   # 5      (prints "none" for non-terms)
expseq term 5                        # 50625  (the 5th term)
expseq seq 10                        # the first 10 terms, one per line
expseq near 5 --radius 100           # Python only: primes within 100 of the 5th term
numbers                              # open the menu; `bash install.sh --uninstall` removes both
```
Without installing: `./build/expseq sum 5` (C++), `node js/bin/expseq.js sum 5`, `PYTHONPATH=python/src python3 -m exponential_sequence.cli sum 5`.
`numbers` and `expseq` are for sensible sizes: a term or sum with millions of digits takes a long time with the built-in
big integer (see Boost above). Plain-language instructions: `docs/USER_GUIDE.md`; phone setup: `docs/TERMUX.md`.

## Programs and pages
- **Menu (C++)** `./build/expseq_menu`: table, one term, sum, index lookup, verify, benchmark, parameters, geometry grid, primes (option 9).
  Standalone: `c++ -std=c++17 -O2 -Icpp/include cpp/src/menu.cpp -o menu`.
- **Menu (Python, no compiler)** `PYTHONPATH=python/src python3 -m exponential_sequence.menu` - same screens and answers.
- **Table + benchmark (C++)** `./build/expseq_engine 37 77 3 7` prints the exact table (M N B A), saves a CSV, offers a self-checking benchmark.
- **Geometry (browser, offline)** `web/geometry.html` (2D) and `web/geometry3d.html` (three.js r128; `bash scripts/get_three.sh`
  fetches a local copy). Or `bash scripts/serve_geometry.sh` and open http://localhost:8080/geometry.html.

## Layout
```
docs/        SPEC.md (contract), MATH.md, USER_GUIDE.md, TERMUX.md
vectors/     golden.tsv - the cross-language test vectors
python/      pyproject.toml, src/exponential_sequence/{core,primes,cli,menu,bench}.py, tests/
cpp/         include/expseq/{expseq,primes,bigint}.hpp, src/{main,engine,menu}.cpp, tests/, bench/
js/          package.json, src/{index,primes}.js, bin/expseq.js, test/, bench/
web/         geometry.html, geometry3d.html
scripts/     gen_golden.py, bench_all.sh, menu_parity.py, make_release.sh, ...
CMakeLists.txt  Dockerfile  Dockerfile.alpine  install.sh  .github/workflows/main.yml
```

## Making a release archive
`bash scripts/make_release.sh` (commit first) checks that all six version strings agree and that `python/LICENSE` and
`js/LICENSE` match `LICENSE`, then writes `dist/Exponential-sequence-<version>.zip` plus a `.sha256` from the **committed**
files with `git archive`, so `.git/`, `build/`, `results/`, caches and local output can never end up inside.
`--test` additionally unpacks the zip into a temp folder and runs the Python, JS and C++ suites there.

## Contributing a new port
Implement `term`, `prefix_sum`, `inverse_index` per `docs/SPEC.md`, pass every line of `vectors/golden.tsv`, and emit the
benchmark TSV format.

## License
MIT - see `LICENSE`.
