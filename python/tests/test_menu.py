import itertools
import os
import subprocess
import sys
import tempfile
import unittest

from exponential_sequence import power_relation, rows_rise, term

SRC = os.path.join(os.path.dirname(__file__), "..", "src")


def run(*lines, home=None):
    env = dict(os.environ, PYTHONPATH=SRC, HOME=home or tempfile.mkdtemp())
    return subprocess.run([sys.executable, "-m", "exponential_sequence.menu"],
                          input="\n".join(lines) + ("\n" if lines else ""),
                          capture_output=True, text=True, env=env, timeout=120)


def params(m, b, a):
    return ("7", "4", str(m), str(b), str(a))


class TestHelpers(unittest.TestCase):
    def test_power_relation_and_rise_match_brute_force(self):
        bases = [2, 3, 4, 5, 6, 8, 9, 10, 27, 36, 45]
        for B, A in itertools.product(bases, bases):
            for M in range(1, 8):
                seen, dup = set(), False
                for i in range(1, 31):
                    for j in range(1, M + 1):
                        v = B ** i * A ** j
                        dup = dup or v in seen
                        seen.add(v)
                rel = power_relation(B, A)
                self.assertEqual(rel is not None and rel[1] <= M - 1, dup, (M, B, A))
                seq = [term(k, M, B, A) for k in range(1, 60)]
                self.assertEqual(rows_rise(M, B, A), all(x < y for x, y in zip(seq, seq[1:])), (M, B, A))


class TestMenuFixesKnownScriptBugs(unittest.TestCase):
    """Regressions for a hand-written menu that looked right but was not."""

    def test_index_lookup_works_when_sequence_is_not_increasing(self):
        # M=3, B=2, A=5: 250 (k=3) is followed by 20 (k=4); a "stop when value > target" search misses 20.
        r = run(*params(3, 2, 5), "4", "20", "4", "100", "4", "21", "0")
        self.assertIn("term number k = 4 ", r.stdout)
        self.assertIn("term number k = 5 ", r.stdout)
        self.assertIn("Not a term of this sequence.", r.stdout)

    def test_invalid_parameters_are_rejected_not_crashing(self):
        r = run("7", "4", "0", "", "", "", "0")          # M = 0 must be refused
        self.assertIn("Must be between 1 and", r.stdout)
        self.assertNotIn("Traceback", r.stderr)
        r = run("7", "4", "", "1", "", "", "0")          # B = 1 must be refused
        self.assertIn("Must be between 2 and", r.stdout)

    def test_verify_really_compares_and_reports(self):
        r = run("5", "300", "0")
        self.assertIn("OK: closed form equals the term-by-term sum.", r.stdout)
        self.assertIn("OK: index lookup finds those terms.", r.stdout)

    def test_end_of_input_exits_cleanly(self):
        for inp in ([], ["2"], ["4"]):
            r = run(*inp)
            self.assertEqual(r.returncode, 0)
            self.assertNotIn("Traceback", r.stderr)
            self.assertIn("Bye.", r.stdout)

    def test_huge_numbers_do_not_hit_python_digit_limit(self):
        r = run("7", "4", "3", "45", "5", "1", "9000", "n", "0")       # 45^3000 has ~4960 digits
        self.assertNotIn("Traceback", r.stderr)
        self.assertNotIn("Exceeds the limit", r.stdout + r.stderr)
        self.assertIn("9000", r.stdout)

    def test_geometry_uses_real_lattice_and_reports_repeats(self):
        r = run(*params(7, 3, 3), "8", "", "0")
        self.assertIn("Repeats: YES", r.stdout)
        self.assertIn("a = 27", r.stdout)
        self.assertIn("at k=2, 8", r.stdout)
        r = run(*params(3, 2, 5), "8", "", "0")                         # only M=3 columns exist
        self.assertIn("12 cells, 12 different values", r.stdout)
        self.assertIn("Repeats: never", r.stdout)

    def test_primes_menu(self):
        r = run("9", "1", "97", "9", "1", "561", "9", "1", "3317044064679887385961981", "0")
        self.assertIn("97 is prime.", r.stdout)
        self.assertIn("561 is composite (divisible by 3).", r.stdout)
        self.assertIn("is probably prime (passed 13 Miller-Rabin tests).", r.stdout)
        r = run("9", "2", "22", "30", "9", "3", "22", "0")          # M=37, B=3, A=7: a_22 = 11729463145748964147
        self.assertIn("a_k = 11729463145748964147   (never prime: a multiple of 3 and 7)", r.stdout)
        self.assertIn("a_k+116 = 11729463145748964263", r.stdout)
        self.assertIn("a_k-46 = 11729463145748964101", r.stdout)
        r = run("9", "1", "1" + "0" * 300, "0")
        self.assertIn("limited to 300 digits", r.stdout)


if __name__ == "__main__":
    unittest.main()
