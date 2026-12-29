"""Exact row-block exponential sequences.

Definition (see docs/SPEC.md)::

    a_k = B**(q+1) * A**(r+1)      where  q, r = divmod(k-1, M),  k >= 1

Rows of M terms; row q+1 holds B**(q+1) * A**1 .. B**(q+1) * A**M.
All results are exact (Python ints are arbitrary precision).
"""
from __future__ import annotations

import math
import operator
from typing import Iterator, Optional

MAX_BASE = 1 << 32          # B and A must be < 2**32 (portable across languages)
DEFAULT_B = 45
DEFAULT_A = 5
CHECK_PRIME = 4294967291    # largest prime < 2**32, used for cross-language checksums


def _as_int(x, name: str) -> int:
    """Return x as an int; floats, strings, None ... raise TypeError (ints, bools and numpy ints are fine)."""
    try:
        return operator.index(x)
    except TypeError:
        raise TypeError(f"{name} must be an integer, got {type(x).__name__}") from None


def check_params(M: int, B: int, A: int) -> None:
    M, B, A = _as_int(M, "M"), _as_int(B, "B"), _as_int(A, "A")
    if M < 1:
        raise ValueError("M must be >= 1")
    if not (2 <= B < MAX_BASE):
        raise ValueError("B must satisfy 2 <= B < 2**32")
    if not (2 <= A < MAX_BASE):
        raise ValueError("A must satisfy 2 <= A < 2**32")


def geo(x: int, n: int) -> int:
    """Geometric sum x^1 + x^2 + ... + x^n  (0 when n == 0)."""
    if n < 0:
        raise ValueError("n must be >= 0")
    return (x ** (n + 1) - x) // (x - 1)


def term(k: int, M: int, B: int = DEFAULT_B, A: int = DEFAULT_A) -> int:
    """k-th term (1-indexed)."""
    check_params(M, B, A)
    k = _as_int(k, "k")
    if k < 1:
        raise ValueError("k must be >= 1")
    q, r = divmod(k - 1, M)
    return B ** (q + 1) * A ** (r + 1)


def prefix_sum(N: int, M: int, B: int = DEFAULT_B, A: int = DEFAULT_A) -> int:
    """Sum of the first N terms with O(1) big-number operations (closed form).

    S(N) = geo(A, M) * geo(B, q) + B**(q+1) * geo(A, r),  q, r = divmod(N, M)
    """
    check_params(M, B, A)
    N = _as_int(N, "N")
    if N < 0:
        raise ValueError("N must be >= 0")
    q, r = divmod(N, M)
    total = geo(A, M) * geo(B, q)
    if r:
        total += B ** (q + 1) * geo(A, r)
    return total


def sequence(n: int, M: int, B: int = DEFAULT_B, A: int = DEFAULT_A) -> Iterator[int]:
    """Yield the first n terms using one small multiplication per term."""
    check_params(M, B, A)
    n = _as_int(n, "n")
    row = 1
    cur = 0
    for k in range(n):
        if k % M == 0:
            row *= B
            cur = row * A
        else:
            cur *= A
        yield cur


def sum_loop(N: int, M: int, B: int = DEFAULT_B, A: int = DEFAULT_A) -> int:
    """O(N) reference/baseline: sum the terms one by one."""
    return sum(sequence(N, M, B, A))


def inverse_index_reference(value: int, M: int, B: int = DEFAULT_B, A: int = DEFAULT_A) -> Optional[int]:
    """Slow, obviously-correct oracle: peel B off one factor at a time (O(log value) big
    divisions). Kept for testing and benchmarking against `inverse_index`."""
    check_params(M, B, A)
    value = _as_int(value, "value")
    if value < 1:
        return None
    cur, i = value, 0
    while True:
        cur, rem = divmod(cur, B)
        if rem:
            return None
        i += 1
        k = _match_row(cur, i, M, A)
        if k is not None:
            return k


def _match_row(w: int, i: int, M: int, A: int) -> Optional[int]:
    """If w == A**j with 1 <= j <= M return the index of B**i * A**j, else None."""
    j = 0
    while j <= M:
        w2, rem = divmod(w, A)
        if rem:
            break
        w, j = w2, j + 1
    if w == 1 and 1 <= j <= M:
        return (i - 1) * M + j
    return None


def _shares_all_primes(B: int, A: int) -> bool:
    """True iff every prime factor of B also divides A (then rows may repeat values)."""
    b = B
    while True:
        g = math.gcd(b, A)
        if g == 1:
            return b == 1
        b //= g


def inverse_index(value: int, M: int, B: int = DEFAULT_B, A: int = DEFAULT_A) -> Optional[int]:
    """Smallest k with term(k) == value, or None if value is not a term.

    Fast path: log2(value) = i*log2(B) + j*log2(A) with 1 <= j <= M pins the row i to a
    window of about M*log2(A)/log2(B) + 3 values. One big division by B**i_lo, then a few
    cheap small divisions, instead of one big division per row.
    """
    check_params(M, B, A)
    value = _as_int(value, "value")
    if value < 1:
        return None
    lb, la = math.log2(B), math.log2(A)
    i = max(1, math.floor((value.bit_length() - 1 - M * la) / lb) - 1)   # safe lower bound
    w, rem = divmod(value, B ** i)
    if rem:
        return None
    if not _shares_all_primes(B, A):
        # B has a prime A lacks => the row is exactly the largest e with B**e | value
        while True:
            w2, rem = divmod(w, B)
            if rem:
                return _match_row(w, i, M, A)
            w, i = w2, i + 1
    while True:                       # dependent bases: try every row, smallest first
        k = _match_row(w, i, M, A)
        if k is not None:
            return k
        w2, rem = divmod(w, B)
        if rem:
            return None
        w, i = w2, i + 1


def _factorize(n: int) -> dict:
    f, p = {}, 2
    while p * p <= n:
        while n % p == 0:
            f[p] = f.get(p, 0) + 1
            n //= p
        p += 1
    if n > 1:
        f[n] = f.get(n, 0) + 1
    return f


def power_relation(B: int, A: int):
    """Smallest (a, b) >= 1 with B**a == A**b, or None when B and A are not powers of one number.

    Values in the sequence repeat exactly when this relation exists and M > b."""
    fb, fa = _factorize(B), _factorize(A)
    if set(fb) != set(fa):
        return None
    ratio = None
    for p in fb:
        g = math.gcd(fb[p], fa[p])
        r = (fb[p] // g, fa[p] // g)
        if ratio is None:
            ratio = r
        elif r != ratio:
            return None
    u, v = ratio
    return (v, u)


def rows_rise(M: int, B: int, A: int) -> bool:
    """True when every term is larger than the one before: B > A**(M-1)."""
    p = 1
    for _ in range(M - 1):
        p *= A
        if p >= MAX_BASE:
            return False
    return B > p
