#!/usr/bin/env python3
"""Merge bench TSV output from all languages, verify checksums agree, print a table."""
import sys
from collections import defaultdict

rows = defaultdict(dict)   # (op,N,M,B,A) -> lang -> (min_ms, check)
langs = []
for line in open(sys.argv[1]):
    f = line.rstrip("\n").split("\t")
    if len(f) != 9:
        continue
    lang, op, n, m, b, a, mn, md, chk = f
    if lang not in langs:
        langs.append(lang)
    rows[(op, int(n), m, b, a)][lang] = (float(mn), chk)

bad = 0
print(f"{'op':<7}{'N':>9}  " + "".join(f"{l + ' (ms)':>14}" for l in langs) + "  checksum")
for key in sorted(rows, key=lambda k: (k[1], k[0])):
    op, n, m, b, a = key
    res = rows[key]
    checks = {c for _, c in res.values()}
    ok = len(checks) == 1
    bad += not ok
    cells = "".join(f"{res[l][0]:>14.3f}" if l in res else f"{'-':>14}" for l in langs)
    print(f"{op:<7}{n:>9}  {cells}  {'OK ' + checks.pop() if ok else 'MISMATCH ' + str(sorted(checks))}")
print(f"\nparams: M={m} B={b} A={a}; checksum = value mod 4294967291 (index op: found k)")
sys.exit(1 if bad else 0)
