"""Benchmark: closed form vs brute-force loop vs inverse lookup.

Output (TSV, shared by all languages):
lang  op  N  M  B  A  min_ms  median_ms  check
check = value mod 4294967291 (closed/loop) or the found index (index).
"""
from __future__ import annotations

import argparse
import statistics
import sys
import time

from . import core


def _time(fn, repeats, warmup=1):
    for _ in range(warmup):
        res = fn()
    samples = []
    for _ in range(repeats):
        t0 = time.perf_counter_ns()
        res = fn()
        samples.append(time.perf_counter_ns() - t0)
    return min(samples) / 1e6, statistics.median(samples) / 1e6, res


def main(argv=None) -> int:
    if hasattr(sys, "set_int_max_str_digits"):
        sys.set_int_max_str_digits(0)
    p = argparse.ArgumentParser(description="Exponential-sequence Python benchmark")
    p.add_argument("--n", default="1000,10000,100000", help="comma separated N values")
    p.add_argument("--m", type=int, default=3)
    p.add_argument("--b", type=int, default=core.DEFAULT_B)
    p.add_argument("--a", type=int, default=core.DEFAULT_A)
    p.add_argument("--repeats", type=int, default=5)
    p.add_argument("--loop-limit", type=int, default=20000, help="skip the O(N) loop above this N")
    a = p.parse_args(argv)
    P = core.CHECK_PRIME
    for n in (int(x) for x in a.n.split(",")):
        rows = []
        mn, md, v = _time(lambda: core.prefix_sum(n, a.m, a.b, a.a), a.repeats)
        rows.append(("closed", mn, md, v % P))
        if n <= a.loop_limit:
            mn, md, v2 = _time(lambda: core.sum_loop(n, a.m, a.b, a.a), max(1, a.repeats // 2))
            assert v2 == v, "closed form disagrees with loop"
            rows.append(("loop", mn, md, v2 % P))
        t = core.term(n, a.m, a.b, a.a)
        mn, md, k = _time(lambda: core.inverse_index(t, a.m, a.b, a.a), a.repeats)
        rows.append(("index", mn, md, k))
        if n <= a.loop_limit:
            mn, md, k2 = _time(lambda: core.inverse_index_reference(t, a.m, a.b, a.a), max(1, a.repeats // 2))
            assert k2 == k, "fast inverse disagrees with reference"
            rows.append(("index_ref", mn, md, k2))
        for op, mn, md, chk in rows:
            print(f"python\t{op}\t{n}\t{a.m}\t{a.b}\t{a.a}\t{mn:.3f}\t{md:.3f}\t{chk}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
