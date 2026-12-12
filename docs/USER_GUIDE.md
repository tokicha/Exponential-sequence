# Number Machine - user guide

An exact calculator for **row-block exponential sequences**:

    a_k = B^ceil(k/M) * A^(((k-1) mod M)+1)        (you choose M, B and A)

Numbers never overflow or round: a term with 30 or 3,000 digits is exact.

## Install (Android Termux or Linux)
1. Install **Termux** from F-Droid or GitHub (not the old Play Store build).
2. In Termux:
   ```bash
   pkg update -y && pkg upgrade -y
   pkg install -y unzip
   termux-setup-storage
   cp ~/storage/downloads/Exponential-sequence.zip ~
   unzip -o Exponential-sequence.zip
   cd Exponential-sequence
   bash install.sh
   ```
   (If the download was saved as `Exponential-sequence-3.zip` or similar, use that name.)
3. When it says `self-test passed`, you are done.

Uninstall: `bash install.sh --uninstall`.  Update: unzip the new version and run `bash install.sh` again.

## Use
Type `numbers` and press Enter. Pick a number from the menu:

| key | what it does |
|---|---|
| 1 | table of the first N terms (can save an exact CSV) |
| 2 | one term, a_k |
| 3 | sum of the first N terms (instant, closed form) |
| 4 | find which term a value is (or "not a term") |
| 5 | check the fast formula against adding term by term |
| 6 | speed test |
| 7 | change M, B, A (presets or your own) |
| 8 | geometry: grid of the terms, marks repeated values, says whether values can ever repeat |
| 9 | primes: test any number, list the primes near a term, find the next and previous prime |
| 0 | exit |

Option 9 opens a small primes menu:
- **Is a number prime?** Type digits. You get *prime*, *composite* (with a small factor when there is one), or *probably prime*.
  Below 3.3 x 10^24 the answer is a proof; above that it is "probably prime" (it passed 13 Miller-Rabin tests; no composite
  is known to fool them, but it is not proven). Limit: 300 digits.
- **Primes near the k-th term:** every prime within a radius (default 100) of a_k, shown as `a_k+12`, `a_k-46`, ...
  The terms themselves are never prime (they are multiples of B and A). Only offsets that survive a quick sieve by small primes
  are fully tested; the screen says how many were.
- **Next and previous prime** around a_k (looks up to 100000 away).

Option 8 draws the index grid (rows = turns, columns = place in the turn). Cells with the same letter have the
same value; `.` means the value appears once. For example M=7, B=3, A=3 repeats values (27 is both term 2 and term 8),
while 3 and 7 never repeat.

Enter on an empty line goes back. Very long numbers show the first/last digits and the digit count,
and offer to save every digit to a file.

Saved files go to the `numbers_output` folder in your home folder: `ls ~/numbers_output`.
Do **not** open the CSV in a spreadsheet app: spreadsheets round numbers above 15 digits.
View it with `cat ~/numbers_output/<file>.csv` or `less`.

One-line answers without the menu:
```bash
expseq sum 5                       # 67725 (defaults M=3 B=45 A=5)
expseq -M 37 -B 3 -A 7 term 22     # 11729463145748964147
expseq -M 37 -B 3 -A 7 index 441   # 39
```

## Python version of the menu (no compiler needed)
```bash
cd ~/Exponential-sequence/python
PYTHONPATH=src python -m exponential_sequence.menu       # or:  pip install -e .   then   numbers-py
```
It has the same eight options and prints exactly the same screens and answers as `numbers` (checked by `scripts/menu_parity.py`
in CI). Use it if you cannot build the C++ program. It is slower for very large N.

## Geometry canvas (pictures in your browser)
`web/geometry.html` draws the sequence as geometry. It works offline: one file, no libraries.

Open it one of two ways:
- **From Termux:** `bash scripts/serve_geometry.sh`, then open `http://localhost:8080/geometry.html` in Chrome on the same phone.
- **As a file:** copy `web/geometry.html` to your phone's Downloads, then open it from a file manager with Chrome.

Views (menu at the bottom of the page):
- **Lattice + level lines** - the rows-by-columns grid. Lines join cells with equal value; they all run at
  `atan(log A / log B)` degrees (45 for 3/3, 26.6 for 4/2, 60.6 for 3/7).
- **3D mesh surface** - height = log10(value); the terms sit on a tilted plane. Drag to rotate, pinch to zoom.
- **Spiral / helix** - one turn = M terms. With radius = log10(value), equal values sit on the same ring.
- **Spiral twist per row** - in the spiral (2D) and helix (3D) views, each new row can be turned by an extra angle: none, half a
  step (180/M degrees), golden 137.5, or your own. With twist 0 you get straight spokes; with a half-step twist alternate tiers sit
  between each other (like branch whorls on a panicle). M=1 with the golden twist and radius sqrt(k) is exactly the sunflower layout.
- **Phyllotaxis** - a sunflower layout (golden angle 137.5 degrees, or 360/M). A comparison lens, not part of the maths.
- **Log line** - every term on a log10 axis; stacked dots share a value.

Tap any point for its exact value and the other `k` with the same value. Presets are the buttons under the picture.

## 3D version with three.js (`web/geometry3d.html`)
Real three.js scene: lit spheres for the terms, a surface mesh, and orbit controls (drag, pinch, tap a sphere).
- **Surface plane** - height = log10(value). Materials: *Special contour shader* (lines at equal-value levels),
  *Standard* (lit), *Wireframe*, or none.
- **Helix** - one turn = M terms; height = log value (equal values share a ring) or turn number.
- **Phyllotaxis disc** - golden angle, 360/M or custom; optional height = log value.

three.js is loaded from a pinned CDN copy (r128) the first time, so open the page while online. To use it offline:
```bash
bash scripts/get_three.sh          # downloads web/three.min.js once
bash scripts/serve_geometry.sh     # then open http://localhost:8080/geometry3d.html
```
If three.js cannot load, the page says so and links to the 2D page, which needs nothing.

## What it can and cannot do
- Can: any M (terms per row), B and A from 2 to 4,294,967,295; terms, sums, reverse lookup; exact at any size.
- Cannot: arbitrary formulas (Fibonacci, polynomials, ...). It covers this one family only.
- Menu limit: term numbers and N up to 20,000,000. `expseq` has no such menu limit but huge answers need time and memory.
- Rows are not always increasing (for example 3/7 with M >= 2); every value is still exact.

## Troubleshooting
| problem | fix |
|---|---|
| `numbers: command not found` | `export PATH="$PREFIX/bin:$PATH"` (Termux) or `export PATH="$HOME/.local/bin:$PATH"` (Linux), then retry |
| installer says no compiler | `pkg install -y clang` (Termux) |
| `cmake` errors after install | not needed for `install.sh`; run `pkg upgrade -y` if you use CMake elsewhere |
| something looks wrong | menu option 5 re-checks the maths; send the screen to the developer |

Version: run `numbers --version`.
