import os
import sys
import unittest

if hasattr(sys, "set_int_max_str_digits"):
    sys.set_int_max_str_digits(0)

import random  # noqa: E402

from exponential_sequence import (inverse_index, inverse_index_reference,  # noqa: E402
                                  prefix_sum, sequence, sum_loop, term)

GOLDEN = os.path.join(os.path.dirname(__file__), "..", "..", "vectors", "golden.tsv")
PARAM_SETS = [(45, 5), (2, 5), (4, 2), (7, 3), (3, 2), (2, 2)]


class TestSpec(unittest.TestCase):
    def test_paper_example(self):
        self.assertEqual([term(k, 3) for k in range(1, 6)], [225, 1125, 5625, 10125, 50625])
        self.assertEqual(prefix_sum(5, 3), 67725)

    def test_closed_form_matches_brute_force(self):
        for B, A in PARAM_SETS:
            for M in range(1, 7):
                for N in range(0, 60):
                    self.assertEqual(prefix_sum(N, M, B, A), sum_loop(N, M, B, A))
                    self.assertEqual(sum_loop(N, M, B, A),
                                     sum(term(k, M, B, A) for k in range(1, N + 1)))

    def test_sequence_matches_term(self):
        got = list(sequence(40, 4, 45, 5))
        self.assertEqual(got, [term(k, 4) for k in range(1, 41)])

    def test_inverse_roundtrip_first_occurrence(self):
        for B, A in PARAM_SETS:
            for M in range(1, 6):
                first = {}
                for k in range(1, 80):
                    first.setdefault(term(k, M, B, A), k)
                for v, k in first.items():
                    self.assertEqual(inverse_index(v, M, B, A), k)

    def test_non_members(self):
        for v in (0, 1, 5, 45, 224, 226, 225 * 7):
            self.assertIsNone(inverse_index(v, 3))

    def test_validation(self):
        for bad in (lambda: term(0, 3), lambda: term(1, 0), lambda: term(1, 3, 1, 5),
                    lambda: term(1, 3, 45, 1), lambda: prefix_sum(-1, 3),
                    lambda: term(1, 3, 1 << 32, 5)):
            with self.assertRaises(ValueError):
                bad()

    def test_huge_closed_form_is_fast_and_exact(self):
        N, M = 200_000, 3
        s = prefix_sum(N, M)
        self.assertEqual(s % 4294967291, sum_loop(N, M) % 4294967291)


class TestFastInverse(unittest.TestCase):
    def test_matches_reference(self):
        rnd = random.Random(1234)
        sets = [(45, 5), (3, 7), (2, 5), (4, 2), (10, 10), (2, 2), (7, 3), (6, 4),
                (4294967295, 4294967291), (2, 4294967295)]
        for B, A in sets:
            for M in (1, 2, 3, 4, 7, 20, 150):
                for _ in range(25):
                    k = rnd.randint(1, 600)
                    v = term(k, M, B, A)
                    probes = [v, v + 1, v - 1, v * rnd.choice([2, 3, 5, 7, B, A]),
                              v // rnd.choice([2, 3, B, A]), v * B, v * A,
                              B ** rnd.randint(1, 80), A ** rnd.randint(1, M + 2),
                              rnd.getrandbits(rnd.randint(1, 400))]
                    for x in probes:
                        self.assertEqual(inverse_index(x, M, B, A),
                                         inverse_index_reference(x, M, B, A),
                                         (B, A, M, k, x))

    def test_first_occurrence_with_duplicates(self):
        for B, A, M in [(4, 2, 3), (10, 10, 4), (2, 2, 5), (8, 2, 6)]:
            first = {}
            for k in range(1, 300):
                first.setdefault(term(k, M, B, A), k)
            for v, k in first.items():
                self.assertEqual(inverse_index(v, M, B, A), k)

    def test_huge_value_is_fast(self):
        v = term(2_000_000, 3, 3, 7)
        self.assertEqual(inverse_index(v, 3, 3, 7), 2_000_000)


class TestPrimes(unittest.TestCase):
    @staticmethod
    def _sieve(n):
        sv = bytearray([1]) * (n + 1)
        sv[0] = sv[1] = 0
        for i in range(2, int(n ** 0.5) + 1):
            if sv[i]:
                sv[i * i::i] = bytearray(len(sv[i * i::i]))
        return sv

    @staticmethod
    def _mr64(n):
        """Independent oracle: Miller-Rabin with the Jaeschke/Sinclair 7 bases, proven for all n < 2**64."""
        if n < 2:
            return False
        for p in (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37):
            if n % p == 0:
                return n == p
        d, s_ = n - 1, 0
        while d % 2 == 0:
            d //= 2
            s_ += 1
        for a in (2, 325, 9375, 28178, 450775, 9780504, 1795265022):
            a %= n
            if a == 0:
                continue
            x = pow(a, d, n)
            if x in (1, n - 1):
                continue
            for _ in range(s_ - 1):
                x = x * x % n
                if x == n - 1:
                    break
            else:
                return False
        return True

    def test_classify_matches_sieve(self):
        from exponential_sequence.primes import classify
        sv = self._sieve(200000)
        for n in range(200001):
            kind, f = classify(n)
            self.assertEqual(kind in ("prime", "probable"), bool(sv[n]), n)
            if kind == "composite" and f is not None:
                self.assertTrue(n % f == 0 and n != f)

    def test_classify_matches_independent_64bit_test(self):
        import random
        from exponential_sequence.primes import classify
        rnd = random.Random(99)
        for bits in (20, 31, 32, 33, 48, 63, 64):
            for _ in range(400):
                n = rnd.getrandbits(bits) | 1
                self.assertEqual(classify(n)[0] in ("prime", "probable"), self._mr64(n), n)

    def test_known_primes_pseudoprimes_and_the_proof_limit(self):
        from exponential_sequence.primes import DETERMINISTIC_BELOW, classify
        for n in (2 ** 61 - 1, 2 ** 64 - 59):
            self.assertEqual(classify(n)[0], "prime", n)                       # below the proof limit: proven
        for n in (2 ** 89 - 1, 2 ** 107 - 1, 2 ** 127 - 1, 2 ** 521 - 1):
            self.assertEqual(classify(n)[0], "probable", n)                    # prime, but above the limit: not proven here
        for n in (2 ** 67 - 1, 561, 3215031751, 3825123056546413051):
            self.assertEqual(classify(n)[0], "composite", n)                   # incl. strong pseudoprimes
        # smallest strong pseudoprime to the bases 2..37; the 13th base (41) is what rejects it
        self.assertEqual(classify(318665857834031151167461)[0], "composite")
        # smallest strong pseudoprime to all 13 bases: composite, but beyond the proof limit it is reported 'probable'
        self.assertEqual(DETERMINISTIC_BELOW, 3317044064679887385961981)
        self.assertEqual(classify(3317044064679887385961981)[0], "probable")

    def test_sieved_equals_unsieved(self):
        from exponential_sequence.primes import primes_near
        for B, A, M, k in [(3, 7, 3, 1), (3, 7, 3, 9), (3, 7, 3, 60), (45, 5, 3, 25),
                           (2, 5, 4, 30), (4, 2, 3, 20), (10, 10, 2, 15)]:
            a = term(k, M, B, A)
            self.assertEqual(primes_near(a, 300), primes_near(a, 300, sieve=False))

    def test_near_next_prev_are_exactly_the_primes(self):
        from exponential_sequence.primes import next_prime, prev_prime, scan_near
        sv = self._sieve(100000)
        for a in (4, 10, 21, 63, 225, 1029, 9261, 11907, 50625):
            found, tested = scan_near(a, 150)
            expect = [(d, a + d) for d in range(-150, 151) if d and a + d >= 2 and sv[a + d]]
            self.assertEqual(found, expect, a)
            self.assertLessEqual(tested, len(expect) + 301)
            d, p = next_prime(a)
            self.assertTrue(sv[p] and p > a and not any(sv[x] for x in range(a + 1, p)), a)
            d, p = prev_prime(a)
            self.assertTrue(sv[p] and p < a and not any(sv[x] for x in range(p + 1, a)), a)

    def test_terms_are_never_prime_and_forbidden_offsets_excluded(self):
        from exponential_sequence.primes import primes_near
        for k in (1, 5, 30):
            a = term(k, 3, 3, 7)
            ps = primes_near(a, 500)
            self.assertNotIn(a, ps)
            # p in (2, 3, 7) are the only primes allowed at a 'forbidden' offset (they divide a term themselves)
            self.assertTrue(all(p in (2, 3, 7) or ((p - a) % 2 == 0 and (p - a) % 3 and (p - a) % 7) for p in ps))


class TestRegressions(unittest.TestCase):
    def test_non_integers_are_rejected_not_silently_floated(self):
        for bad in (lambda: term(2.5, 3), lambda: term(3.0, 3), lambda: prefix_sum(5.0, 3),
                    lambda: inverse_index(50625.0, 3), lambda: term(1, 3.0), lambda: term(1, 3, 45.0, 5),
                    lambda: term("5", 3), lambda: list(sequence(2.0, 3))):
            with self.assertRaises(TypeError):
                bad()

    def test_next_prime_below_two_terminates(self):
        from exponential_sequence.primes import next_prime, prev_prime, scan_near
        self.assertEqual(next_prime(0), (2, 2))
        self.assertEqual(next_prime(1), (1, 2))
        self.assertEqual(next_prime(-5), (7, 2))
        self.assertIsNone(prev_prime(2))
        self.assertEqual(scan_near(3, 5)[0], [(-1, 2), (2, 5), (4, 7)])

    def test_primes_are_part_of_the_public_api(self):
        import exponential_sequence as es
        for name in ("classify", "is_probable_prime", "next_prime", "prev_prime", "primes_near", "scan_near"):
            self.assertTrue(callable(getattr(es, name)), name)
            self.assertIn(name, es.__all__)


class TestGolden(unittest.TestCase):
    def test_all_vectors(self):
        n = 0
        with open(GOLDEN) as f:
            for line in f:
                if not line.strip() or line.startswith("#"):
                    continue
                op, M, B, A, arg, exp = line.split()
                M, B, A, arg = int(M), int(B), int(A), int(arg)
                if op == "term":
                    self.assertEqual(str(term(arg, M, B, A)), exp)
                elif op == "sum":
                    self.assertEqual(str(prefix_sum(arg, M, B, A)), exp)
                else:
                    k = inverse_index(arg, M, B, A)
                    self.assertEqual("none" if k is None else str(k), exp)
                n += 1
        self.assertGreater(n, 300)


if __name__ == "__main__":
    unittest.main()
