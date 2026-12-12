"""Prime tools for sequence terms (pure Python).

Every term a_k = B^e1 * A^e2 (e1, e2 >= 1) is a multiple of B*A, so it is never prime. For a term `a` and a small
prime p dividing it, a+d is divisible by p exactly when p divides d, so offsets can be sieved by small primes before the
expensive Miller-Rabin test.

Miller-Rabin with the 13 prime bases 2..41 is deterministic (a proof, not a guess) for n < 3,317,044,064,679,887,385,961,981
(about 3.3e24). Above that the answer is "probably prime" (no composite is known to pass, but it is not proven).
"""
from __future__ import annotations

from typing import List, Optional, Tuple

_SMALL = (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47)
_SMALL_SET = frozenset(_SMALL)
_MR_BASES = (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41)
DETERMINISTIC_BELOW = 3317044064679887385961981
SEARCH_LIMIT = 100_000      # how far next_prime / prev_prime look


def _mr(n: int) -> bool:
    """Miller-Rabin for odd n > 47 with no factor in _SMALL."""
    d, s = n - 1, 0
    while d % 2 == 0:
        d //= 2
        s += 1
    for a in _MR_BASES:
        x = pow(a, d, n)
        if x == 1 or x == n - 1:
            continue
        for _ in range(s - 1):
            x = x * x % n
            if x == n - 1:
                break
        else:
            return False
    return True


def classify(n: int) -> Tuple[str, Optional[int]]:
    """('small' | 'prime' | 'probable' | 'composite', smallest small factor or None)."""
    if n < 2:
        return ("small", None)
    for p in _SMALL:
        if n % p == 0:
            return ("prime", None) if n == p else ("composite", p)
    if not _mr(n):
        return ("composite", None)
    return ("prime", None) if n < DETERMINISTIC_BELOW else ("probable", None)


def is_probable_prime(n: int) -> bool:
    return classify(n)[0] in ("prime", "probable")


def _cand(x: int, res: List[int], d: int, counter: List[int]) -> bool:
    """Is a+d (= x) prime? res[i] = a mod _SMALL[i]; counter[0] counts full Miller-Rabin runs."""
    if x < 2:
        return False
    if x in _SMALL_SET:
        return True
    for p, r in zip(_SMALL, res):
        if (r + d) % p == 0:
            return False
    counter[0] += 1
    return _mr(x)


def scan_near(a: int, radius: int) -> Tuple[List[Tuple[int, int]], int]:
    """([(offset, prime)...], number of full tests) for every prime within `radius` of a (offset 0 skipped)."""
    res = [a % p for p in _SMALL]
    found, counter = [], [0]
    for d in range(-radius, radius + 1):
        x = a + d
        if d == 0 or x < 2:
            continue
        if _cand(x, res, d, counter):
            found.append((d, x))
    return found, counter[0]


def next_prime(a: int, limit: int = SEARCH_LIMIT) -> Optional[Tuple[int, int]]:
    """(offset d > 0, prime a+d) for the first prime above a, or None within `limit`."""
    res, counter = [a % p for p in _SMALL], [0]
    for d in range(1, limit + 1):
        if _cand(a + d, res, d, counter):
            return d, a + d
    return None


def prev_prime(a: int, limit: int = SEARCH_LIMIT) -> Optional[Tuple[int, int]]:
    """(offset d > 0, prime a-d) for the last prime below a, or None."""
    res, counter = [a % p for p in _SMALL], [0]
    for d in range(1, min(limit, a - 2) + 1):
        if _cand(a - d, res, -d, counter):
            return d, a - d
    return None


def primes_near(a: int, radius: int, sieve: bool = True) -> List[int]:
    """All (probable) primes p with |p - a| <= radius, ascending. sieve=False tests every offset (slow oracle)."""
    if radius < 0:
        raise ValueError("radius must be >= 0")
    if sieve:
        return [x for _, x in scan_near(a, radius)[0]]
    return [x for x in range(max(2, a - radius), a + radius + 1) if x != a and is_probable_prime(x)]
