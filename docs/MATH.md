# Math notes and honest complexity

## Derivation
Row `i` (1-based) sums to `B^i * (A + ... + A^M) = B^i * geo(A, M)`. `q` full rows give
`geo(A, M) * (B + ... + B^q) = geo(A, M) * geo(B, q)`. The partial row `q+1` has `r` terms:
`B^(q+1) * geo(A, r)`. Check (N=5, M=3): `geo(5,3)=155`, `geo(45,1)=45` -> 6975; remainder `45^2 * geo(5,2) = 2025*30 = 60750`; total 67725.

## Prime-factor form (for the 45/5 case)
`45 = 3^2 * 5`, so `a_k = 3^(2(q+1)) * 5^(q+r+2)`. The exponent of 3 gives the row.

## What "O(1)" means
`prefix_sum` does a constant number of big-number operations (about 3 exponentiations, 2 subtractions, 2 small
divisions, 2 multiplications), **independent of N**. It is not constant time: `45^q` has `~1.65*q` digits, so the cost
grows with the size of the answer (dominated by big multiplication). For N = 10^5 the closed form took ~4-17 ms vs.
seconds for the loop in the benchmarks. The answer itself has O(N/M) digits, so no algorithm can beat O(N/M) just to write it down.

## When do values repeat? (geometry)
`log10 a_k = e1*log10(B) + e2*log10(A)`: every term is a point of an `e1 x e2` grid projected onto a line.
Two grid points land on the same value exactly when `B^a = A^b` for some whole numbers a, b >= 1 (B and A are powers of
one number; then `log B / log A = b/a` is rational) and `M > b` for the smallest such b. Otherwise `log B / log A` is
irrational and every term is different. Checked against brute force on 2,888 (M, B, A) combinations. Examples:
3/3 (a=b=1) repeats for M >= 2; 4/2 (4^1 = 2^2) for M >= 3; 8/2 (8^1 = 2^3) for M >= 4; 3/7 never.
Menu option 8 shows this as a grid. In the lattice picture, equal-value points lie on straight lines whose angle to the
row direction is `atan(log A / log B)`: the level lines of the plane `log10 value = e1 log B + e2 log A` (see `web/geometry.html`).

## Twist per row and phyllotaxis
Placing term `(e1, e2)` at angle `(e2-1)*360/M + (e1-1)*tw` degrees gives M spokes per row, each row rotated by `tw`.
With `M = 1` the angle is `(k-1)*tw`, and `tw = 137.5077...` degrees with radius `~ sqrt(k)` is the Vogel sunflower model, so
golden-angle phyllotaxis is the M = 1 member of this family. A half-step twist `tw = 180/M` interleaves alternate rows.
(`web/geometry.html` spiral view, `web/geometry3d.html` helix view; the computed angles are tested against this formula.)

## Inverse index
Given `v = B^i * A^j` with `1 <= j <= M`, `log2 v = i*log2 B + j*log2 A`, so the bit length of `v` pins the row `i` to a window
of about `M*log2(A)/log2(B) + 3` values. The algorithm:
1. `i_lo = max(1, floor((bits(v) - 1 - M*log2 A)/log2 B) - 1)` (safe lower bound).
2. One big division `w = v / B^i_lo` (exact, else *none*). The quotient is small, so this is cheap.
3. If `B` has a prime factor that `A` lacks (e.g. 45/5, 3/7, 2/5) the row is exactly the largest `e` with `B^e | v`:
   divide `w` by `B` with small divisions while possible, then check `w == A^j`, `1 <= j <= M`.
4. If every prime of `B` divides `A` (e.g. 4/2, 10/10) values can repeat: try each row in the window, smallest first
   (this is what makes the result the *first* occurrence).

Cost: one big power + one big division (about the cost of computing a single term) plus O(window) small divisions,
instead of one big division per row. Measured (M=3, B=3, A=7): N=10^5 took 0.26 ms vs 583 ms for the old method
(`inverse_index_reference`, still in the library as an oracle); N=3*10^6 takes 72 ms in Python.
Worst case: dependent bases with a very large `M` (window and per-row check both grow with `M`).

The "O(log log V)" idea from the original notes (binary search over rows) is **not** used: it needs ordered rows, which
holds only when `B > A^(M-1)` (e.g. 45 > 25 for M=3, but not M=4, and never for 3/7 with M >= 2). The bit-length window
works for every parameter set.

## Primes near terms (`exponential_sequence.primes`, `expseq/primes.hpp`, `js/src/primes.js`; CLI: `expseq near K --radius R`, Python only)
* Terms are never prime (divisible by `B*A`). They are sparse (~`(ln X)^2` of them below X) while primes are not, so the
  primes between two terms follow the prime number theorem: about `integral dt/ln t` between them
  (measured for 3/7, M=3: 26 vs 29.7 estimated for 21..147, 6710 vs 6721 for 11907..83349).
* Local bias: for a term `a` (odd, divisible by 3 and 7) the number `a+d` can be prime only if `d` is even and not a
  multiple of 3 or 7. Those offsets are 2/7 of all offsets but are `2 * 3/2 * 7/6 = 3.5` times likelier to be prime than a
  random number of that size. Measured on 30 terms (1e19..1e47, |d| <= 2000): 3.46x; 0 primes at the other 85,680 offsets.
  This is a heuristic confirmed numerically, not a proof.
* `primes_near` sieves offsets by small primes before Miller-Rabin (13 fixed bases 2..41: a proof for n < 3.3e24 =
  3317044064679887385961981, "probably prime" above that; with only the first 12 bases the proven range would stop at 3.2e23). It is not part of the cross-language contract; ports are possible but need fast modular
  exponentiation in the C++ big-integer.

## Backend notes
* Python: native ints (Karatsuba multiplication). Raise `sys.set_int_max_str_digits` for > 4300-digit text.
* JS: native `BigInt` (fast multiply in modern V8).
* C++: built-in schoolbook `BigUInt` with Knuth algorithm D division (portable, dependency-free) or `-DEXPSEQ_USE_BOOST=ON` for `cpp_int`.
  Both are essentially schoolbook multiplication; for N >~ 10^6 build Boost against GMP (`gmp_int`) if you need more speed.
