"""Interactive menu for the exact sequence engine (pure Python, no dependencies).

    a_k = B^ceil(k/M) * A^(((k-1) mod M)+1)

Same screens and answers as the C++ `numbers` program. Run:  python -m exponential_sequence.menu
"""
from __future__ import annotations

import math
import os
import sys
import time

from . import core, primes

VERSION = "0.1.0"
MAX_N = 20_000_000          # menu limit for term / sum / index (use the CLI beyond this)
SYMBOLS = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
MAX_PRIME_DIGITS = 300      # prime tests are limited to this many digits (same limit in the C++ menu)
MAX_SHOWN_PRIMES = 40


class _EOF(Exception):
    """Input ended (Ctrl-D): leave cleanly."""


class Menu:
    def __init__(self, M: int = 37, B: int = 3, A: int = 7):
        self.M, self.B, self.A = M, B, A

    # ------------------------------------------------------------ input helpers
    def ask(self, prompt: str) -> str:
        print(prompt, end="", flush=True)
        try:
            line = input()
        except EOFError:
            raise _EOF
        return line.strip()

    def ask_yn(self, prompt: str) -> bool:
        return self.ask(prompt) in ("y", "Y")

    def ask_int(self, label, lo, hi, default=None):
        """A whole number in [lo, hi]. Enter takes the default, or goes back (None) when there is none."""
        while True:
            suffix = f" [{default}]: " if default is not None else " (Enter = back): "
            s = self.ask(label + suffix)
            if not s:
                return default
            if not s.isdigit() or len(s) > 19:
                print("  Please type a whole number.")
                continue
            x = int(s)
            if x < lo or x > hi:
                print(f"  Must be between {lo} and {hi}.")
                continue
            return x

    # ------------------------------------------------------------ output helpers
    @staticmethod
    def abbreviate(s: str) -> str:
        if len(s) <= 40:
            return s
        return f"{s[:18]}...{s[-12:]} ({len(s)} digits)"

    @staticmethod
    def out_path(name: str) -> str:
        home = os.environ.get("HOME")
        folder = os.path.join(home, "numbers_output") if home else "numbers_output"
        try:
            os.makedirs(folder, exist_ok=True)
        except OSError:
            return name
        return os.path.join(folder, name)

    def tag(self) -> str:
        return f"M{self.M}_B{self.B}_A{self.A}"

    def show_big(self, title: str, v: int, stub: str):
        s = str(v)
        if len(s) <= 120:
            print(f"{title} = {s}")
            return
        print(f"{title} has {len(s)} digits")
        print(f"  first 40: {s[:40]}")
        print(f"  last 40:  {s[-40:]}")
        if self.ask_yn("Save all digits to a file? (y/n): "):
            name = self.out_path(stub + ".txt")
            with open(name, "w") as f:
                f.write(s + "\n")
            print(f"  saved: {name}")

    # ------------------------------------------------------------ actions
    def do_table(self):
        n = self.ask_int("How many terms", 1, 100000, 20)
        print("\n    k   e1   e2  value\n--------------------------------")
        csv = ["k,Exp1_Ceil,Exp2_Mod,A_k_Value_exact"]
        for k, e1, e2, v in _rows(n, self.M, self.B, self.A):
            s = str(v)
            print(f"{k:5d}{e1:5d}{e2:5d}  {self.abbreviate(s)}")
            csv.append(f"{k},{e1},{e2},{s}")
        print("--------------------------------")
        if self.ask_yn("Save the exact table as CSV? (y/n): "):
            name = self.out_path(f"sequence_{self.tag()}_N{n}.csv")
            with open(name, "w") as f:
                f.write("\n".join(csv) + "\n")
            print(f"  saved: {name}  (do not open in a spreadsheet: it rounds big numbers)")

    def do_term(self):
        k = self.ask_int("Term number k", 1, MAX_N)
        if k is None:
            return
        q, r = divmod(k - 1, self.M)
        print(f"  k={k}: {self.B}^{q + 1} * {self.A}^{r + 1}")
        self.show_big("  a_k", core.term(k, self.M, self.B, self.A), f"term_{self.tag()}_k{k}")

    def do_sum(self):
        n = self.ask_int("Sum of first N terms, N", 0, MAX_N)
        if n is None:
            return
        t = time.perf_counter()
        s = core.prefix_sum(n, self.M, self.B, self.A)
        ms = (time.perf_counter() - t) * 1000
        self.show_big(f"  S({n})", s, f"sum_{self.tag()}_N{n}")
        print(f"  (closed form, {ms:.3f} ms)")

    def do_index(self):
        s = self.ask("Value to look up, digits only (Enter = back): ")
        if not s:
            return
        if not s.isdigit() or len(s) > 1_000_000:
            print("  Type a whole number (digits only).")
            return
        t = time.perf_counter()
        k = core.inverse_index(int(s), self.M, self.B, self.A)
        ms = (time.perf_counter() - t) * 1000
        if k is not None:
            print(f"  It is term number k = {k}   ({ms:.3f} ms)")
        else:
            print(f"  Not a term of this sequence.   ({ms:.3f} ms)")

    def do_verify(self):
        n = self.ask_int("Verify closed form for N (max 200000)", 0, 200000, 1000)
        fast = core.prefix_sum(n, self.M, self.B, self.A)
        slow = core.sum_loop(n, self.M, self.B, self.A)
        print("  OK: closed form equals the term-by-term sum." if fast == slow else "  MISMATCH: please report this.")
        ok = True
        for k in (1, n if n else 1, (n + 1) // 2 or 1):
            r = core.inverse_index(core.term(k, self.M, self.B, self.A), self.M, self.B, self.A)
            if r is None or r > k:       # may be smaller only for repeated values
                ok = False
        print("  OK: index lookup finds those terms." if ok else "  MISMATCH in index lookup.")

    def do_bench(self):
        n = self.ask_int("Benchmark with N terms", 1, MAX_N, 100000)
        best, fast = 1e18, 0
        for _ in range(5):
            t = time.perf_counter()
            fast = core.prefix_sum(n, self.M, self.B, self.A)
            best = min(best, (time.perf_counter() - t) * 1000)
        print(f"  closed form:  {best:.3f} ms (best of 5)")
        if n <= 200000:
            t = time.perf_counter()
            slow = core.sum_loop(n, self.M, self.B, self.A)
            lm = (time.perf_counter() - t) * 1000
            print(f"  term-by-term: {lm:.3f} ms")
            print(f"  speedup:      {lm / best:.0f}x")
            print(f"  results equal: {'yes' if fast == slow else 'NO'}")
        else:
            print("  (term-by-term skipped: N above 200000 would take too long)")
        print(f"  checksum (sum mod {core.CHECK_PRIME}): {fast % core.CHECK_PRIME}")

    def do_params(self):
        print("\n Presets:\n  1  M=37 B=3  A=7   (3^ceil(k/37) * 7^...)\n  2  M=3  B=45 A=5\n  3  M=3  B=2  A=5\n  4  custom")
        c = self.ask_int("Choose", 1, 4)
        if c is None:
            return
        if c == 1:
            self.M, self.B, self.A = 37, 3, 7
        elif c == 2:
            self.M, self.B, self.A = 3, 45, 5
        elif c == 3:
            self.M, self.B, self.A = 3, 2, 5
        else:
            m = self.ask_int("M (terms per row)", 1, 1_000_000_000, self.M)
            b = self.ask_int("B (row base, 2..4294967295)", 2, 4294967295, self.B)
            a = self.ask_int("A (column base, 2..4294967295)", 2, 4294967295, self.A)
            self.M, self.B, self.A = m, b, a
        print(f"  Now using M={self.M} B={self.B} A={self.A}")

    def do_geometry(self):
        rows = self.ask_int("Rows to show (1-8)", 1, 8, 4)
        if rows is None:
            return
        M, B, A = self.M, self.B, self.A
        cols = min(M, 12)
        val = {}
        groups = {}
        for e1 in range(1, rows + 1):
            for e2 in range(1, cols + 1):
                v = core.term((e1 - 1) * M + e2, M, B, A)
                idx = (e1 - 1) * cols + (e2 - 1)
                val[idx] = v
                groups.setdefault(v, []).append(idx)
        cells = rows * cols
        mark = ["."] * cells
        letter, order, repeated = {}, [], 0
        for i in range(cells):
            if len(groups[val[i]]) < 2:
                continue
            if val[i] not in letter:
                letter[val[i]] = SYMBOLS[len(order)] if len(order) < len(SYMBOLS) else "*"
                order.append(val[i])
            mark[i] = letter[val[i]]
            repeated += 1
        print("\n  Grid: row e1 = turn, column e2 = place in turn")
        print("  Same letter = same value.  '.' = value seen once.\n")
        print("      " + "".join(f"{e2:3d}" for e2 in range(1, cols + 1)))
        for e1 in range(1, rows + 1):
            print(f" e1={e1:<2d}" + "".join(f"  {mark[(e1 - 1) * cols + e2 - 1]}" for e2 in range(1, cols + 1)))
        if cols < M:
            print(f"  (first {cols} of {M} columns shown)")
        line = f"\n  {cells} cells, {len(groups)} different values"
        if repeated:
            line += f", {repeated} cells share a value"
        print(line)
        for n, v in enumerate(order):
            if n == 6:
                print(f"  ... and {len(order) - 6} more repeated values")
                break
            g = groups[v]
            ks = ", ".join(str((i // cols) * M + (i % cols) + 1) for i in g[:6]) + (", ..." if len(g) > 6 else "")
            print(f"  {letter[v]} = {self.abbreviate(str(v))}  at k={ks}")
        print(f"\n  log10(value) = e1 x {math.log10(B):.4f} + e2 x {math.log10(A):.4f}")
        rel = core.power_relation(B, A)
        if rel is None:
            print("  Repeats: never. B and A are not powers of\n  one number, so every term is different.")
        elif rel[1] + 1 <= M:
            print(f"  Repeats: YES. {B}^{rel[0]} = {A}^{rel[1]} and M > {rel[1]},\n  so some values appear more than once.")
        else:
            print(f"  Repeats: no for this M, although {B}^{rel[0]} = {A}^{rel[1]}.\n  They start at M = {rel[1] + 1}.")
        rises = core.rows_rise(M, B, A)
        print("  Rises steadily: yes" if rises else "  Rises steadily: no  (needs B > A^(M-1))")

    # ------------------------------------------------------------ primes
    def do_primes(self):
        print("\n Primes:\n  1  Is a number prime?\n  2  Primes near the k-th term\n  3  Next and previous prime around the k-th term")
        c = self.ask_int("Choose", 1, 3)
        if c is None:
            return
        if c == 1:
            s = self.ask("Number to test, digits only (Enter = back): ")
            if not s:
                return
            if not s.isdigit():
                print("  Type a whole number (digits only).")
                return
            n = int(s)
            if len(str(n)) > MAX_PRIME_DIGITS:
                print(f"  Prime tests here are limited to {MAX_PRIME_DIGITS} digits.")
                return
            t = time.perf_counter()
            kind, f = primes.classify(n)
            ms = (time.perf_counter() - t) * 1000
            label = self.abbreviate(str(n))
            if kind == "small":
                msg = f"{label} is not prime (primes start at 2)."
            elif kind == "prime":
                msg = f"{label} is prime."
            elif kind == "probable":
                msg = f"{label} is probably prime (passed 13 Miller-Rabin tests)."
            elif f is not None:
                msg = f"{label} is composite (divisible by {f})."
            else:
                msg = f"{label} is composite (failed a Miller-Rabin test)."
            print(f"  {msg}   ({ms:.3f} ms)")
            return
        k = self.ask_int("Term number k", 1, MAX_N)
        if k is None:
            return
        radius = self.ask_int("Search radius", 1, 10000, 100) if c == 2 else 0
        too_big = f"  a_k has more than {MAX_PRIME_DIGITS} digits; prime search is limited to {MAX_PRIME_DIGITS} digits."
        q, r = divmod(k - 1, self.M)
        if (q + 1) * math.log10(self.B) + (r + 1) * math.log10(self.A) > MAX_PRIME_DIGITS + 2:
            print(too_big)         # estimated from the logs, so a huge a_k is never built
            return
        a = core.term(k, self.M, self.B, self.A)
        if len(str(a)) > MAX_PRIME_DIGITS:
            print(too_big)
            return
        t = time.perf_counter()
        if c == 2:
            found, tested = primes.scan_near(a, radius)
            ms = (time.perf_counter() - t) * 1000
            print(f"  a_k = {self.abbreviate(str(a))}   (never prime: a multiple of {self.B} and {self.A})")
            print(f"  Primes within {radius} of a_k:")
            for d, x in found[:MAX_SHOWN_PRIMES]:
                print(f"    a_k{'+' if d > 0 else '-'}{abs(d)} = {self.abbreviate(str(x))}")
            if len(found) > MAX_SHOWN_PRIMES:
                print(f"    ... and {len(found) - MAX_SHOWN_PRIMES} more")
            if not found:
                print("    none")
            print(f"  {len(found)} found; {tested} candidates needed a full test.   ({ms:.3f} ms)")
        else:
            nxt, prv = primes.next_prime(a), primes.prev_prime(a)
            ms = (time.perf_counter() - t) * 1000
            print(f"  a_k = {self.abbreviate(str(a))}")
            print("  Next prime:     " + (f"a_k+{nxt[0]} = {self.abbreviate(str(nxt[1]))}" if nxt else f"none within {primes.SEARCH_LIMIT}"))
            print("  Previous prime: " + (f"a_k-{prv[0]} = {self.abbreviate(str(prv[1]))}" if prv else f"none within {primes.SEARCH_LIMIT}"))
            print(f"  ({ms:.3f} ms)")

    # ------------------------------------------------------------ main loop
    def print_menu(self):
        M, B, A = self.M, self.B, self.A
        print("\n==============================\n EXPONENTIAL SEQUENCE ENGINE")
        print(f" M={M}  B={B}  A={A}")
        print(f" a_k = {B}^ceil(k/{M}) * {A}^(((k-1) mod {M})+1)")
        print("==============================")
        for line in (" 1  Show table of terms", " 2  One term a_k", " 3  Sum of first N terms",
                     " 4  Find the index of a value", " 5  Verify (closed form vs loop)", " 6  Benchmark",
                     " 7  Change parameters", " 8  Show geometry (grid, repeats)", " 9  Primes (test, near a term, next)", " 0  Exit"):
            print(line)

    def run(self):
        actions = {"1": self.do_table, "2": self.do_term, "3": self.do_sum, "4": self.do_index,
                   "5": self.do_verify, "6": self.do_bench, "7": self.do_params, "8": self.do_geometry, "9": self.do_primes}
        try:
            while True:
                self.print_menu()
                choice = self.ask("Choose: ")
                if choice in ("0", "q", "Q"):
                    break
                if choice in actions:
                    try:
                        actions[choice]()
                    except (ValueError, ArithmeticError, MemoryError) as e:
                        print(f"  Error: {e}")
                elif choice:
                    print("  Please choose 0-9.")
        except _EOF:
            pass
        print("Bye.")


def _rows(n, M, B, A):
    """(k, e1, e2, value) with one small multiplication per term."""
    row = 1
    cur = 0
    for k in range(1, n + 1):
        q, r = divmod(k - 1, M)
        if r == 0:
            row *= B
            cur = row * A
        else:
            cur *= A
        yield k, q + 1, r + 1, cur


def main(argv=None) -> int:
    if hasattr(sys, "set_int_max_str_digits"):
        sys.set_int_max_str_digits(0)       # Python 3.11+ caps int<->text at 4300 digits
    args = sys.argv[1:] if argv is None else argv
    if args:
        if args[0] in ("--version", "-v"):
            print(f"Exponential-sequence {VERSION}")
            return 0
        print(f"Exponential-sequence {VERSION} - interactive number machine (Python)\nRun without arguments to open the menu.")
        return 0 if args[0] in ("--help", "-h") else 2
    Menu().run()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
