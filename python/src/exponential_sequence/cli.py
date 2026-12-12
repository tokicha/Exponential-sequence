"""Command line: expseq term|sum|index|seq."""
from __future__ import annotations

import argparse
import sys

from . import core


def _unlimit_digits() -> None:
    if hasattr(sys, "set_int_max_str_digits"):   # Python >= 3.11 caps int<->str at 4300 digits
        sys.set_int_max_str_digits(0)


def main(argv=None) -> int:
    _unlimit_digits()
    p = argparse.ArgumentParser(prog="expseq", description="Exact row-block exponential sequences")
    p.add_argument("-M", type=int, default=3, help="row length (default 3)")
    p.add_argument("-B", type=int, default=core.DEFAULT_B, help="row base (default 45)")
    p.add_argument("-A", type=int, default=core.DEFAULT_A, help="column base (default 5)")
    sub = p.add_subparsers(dest="cmd", required=True)
    sub.add_parser("term", help="k-th term").add_argument("k", type=int)
    sub.add_parser("sum", help="sum of first N terms").add_argument("N", type=int)
    sub.add_parser("index", help="index of a value").add_argument("value", type=int)
    sub.add_parser("seq", help="print first N terms").add_argument("N", type=int)
    near = sub.add_parser("near", help="primes within RADIUS of the k-th term (Python only)")
    near.add_argument("k", type=int)
    near.add_argument("--radius", type=int, default=100)
    a = p.parse_args(argv)
    try:
        if a.cmd == "term":
            print(core.term(a.k, a.M, a.B, a.A))
        elif a.cmd == "sum":
            print(core.prefix_sum(a.N, a.M, a.B, a.A))
        elif a.cmd == "index":
            k = core.inverse_index(a.value, a.M, a.B, a.A)
            print("none" if k is None else k)
        elif a.cmd == "near":
            from .primes import primes_near
            for pr in primes_near(core.term(a.k, a.M, a.B, a.A), a.radius):
                print(pr)
        else:
            for t in core.sequence(a.N, a.M, a.B, a.A):
                print(t)
    except ValueError as e:
        print(f"error: {e}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
