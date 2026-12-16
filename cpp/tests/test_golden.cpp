// Usage: test_golden path/to/golden.tsv
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "expseq/expseq.hpp"
#include "expseq/primes.hpp"
using namespace expseq;

static int failures = 0;
#define EXPECT(cond, msg) do { if (!(cond)) { ++failures; std::cerr << "FAIL: " << msg << "\n"; } } while (0)

static void unit_tests() {
  EXPECT(big_to_string(term(1, 3)) == "225", "term(1)");
  EXPECT(big_to_string(term(5, 3)) == "50625", "term(5)");
  EXPECT(big_to_string(prefix_sum(5, 3)) == "67725", "paper example");
  EXPECT(big_to_string(big_from_string("000123456789012345678901234567890")) == "123456789012345678901234567890", "string roundtrip");
  EXPECT(big_to_string(big_from_string("010")) == "10" && big_to_string(big_from_string("000225")) == "225", "leading zeros are decimal, never octal");
  EXPECT(big_to_string(big_from_string("0")) == "0" && big_to_string(big_from_string("000")) == "0", "zero strings");
  EXPECT(big_to_string(Big()) == "0", "zero");

  const uint32_t Bs[] = {45, 2, 4, 7, 3, 4294967295u};
  const uint32_t As[] = {5, 5, 2, 3, 2, 4294967291u};
  for (int p = 0; p < 6; ++p)
    for (uint64_t M = 1; M <= 6; ++M)
      for (uint64_t N = 0; N < 60; ++N) {
        std::string c = big_to_string(prefix_sum(N, M, Bs[p], As[p]));
        std::string l = big_to_string(sum_loop(N, M, Bs[p], As[p]));
        EXPECT(c == l, "closed != loop N=" << N << " M=" << M);
      }

  {  // next_prime from 0 / 1 used to loop forever (Miller-Rabin on n = 1)
    auto r0 = next_prime(big_from_u64(0));
    EXPECT(r0 && r0->first == 2 && big_to_string(r0->second) == "2", "next_prime(0) == 2");
    auto r1 = next_prime(big_from_u64(1));
    EXPECT(r1 && r1->first == 1 && big_to_string(r1->second) == "2", "next_prime(1) == 2");
    EXPECT(!prev_prime(big_from_u64(2)), "no prime below 2");
  }

  bool threw = false;
  try { term(0, 3); } catch (const std::invalid_argument&) { threw = true; }
  EXPECT(threw, "term(0) must throw");
  threw = false;
  try { term(1, 3, 1, 5); } catch (const std::invalid_argument&) { threw = true; }
  EXPECT(threw, "B=1 must throw");
}

static uint64_t rng_state = 88172645463325252ull;
static uint64_t rnd() { rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17; return rng_state; }

[[maybe_unused]] static Big random_big(int limbs) {
  Big r;
  for (int i = 0; i < limbs; ++i) {
    uint32_t l;
    switch (rnd() % 5) { case 0: l = 0xFFFFFFFFu; break; case 1: l = 0; break; case 2: l = 0x80000000u; break; default: l = (uint32_t)rnd(); }
    big_mul_small(r, 0x10000u); big_mul_small(r, 0x10000u);  // shift by 32 bits
    big_add_assign(r, big_from_u64(l));
  }
  return r;
}

// Knuth D: a == q*b + r and r < b, many random sizes incl. edge-case limbs.
static void division_tests() {
#ifndef EXPSEQ_USE_BOOST
  for (int t = 0; t < 4000; ++t) {
    Big a = random_big(1 + (int)(rnd() % 40)), b = random_big(1 + (int)(rnd() % 20));
    if (big_is_zero(b)) continue;
    Big q, r;
    big_divmod(a, b, q, r);
    Big back = big_mul(q, b);
    big_add_assign(back, r);
    EXPECT(back == a, "divmod identity, iteration " << t);
    EXPECT(r.cmp(b) < 0, "remainder < divisor, iteration " << t);
  }
#endif
}

// fast inverse_index == oracle == first-occurrence table
static void inverse_tests() {
  const uint32_t Bs[] = {45, 3, 2, 4, 10, 2, 7, 6, 4294967295u, 2};
  const uint32_t As[] = {5, 7, 5, 2, 10, 2, 3, 4, 4294967291u, 4294967295u};
  const uint64_t Ms[] = {1, 2, 3, 4, 7, 20, 60};
  for (int p = 0; p < 10; ++p)
    for (uint64_t M : Ms) {
      for (int t = 0; t < 12; ++t) {
        uint64_t k = 1 + rnd() % 300;
        Big v = term(k, M, Bs[p], As[p]);
        std::vector<Big> probes = {v, big_mul(v, big_from_u64(Bs[p])), big_mul(v, big_from_u64(As[p])),
                                   big_mul(v, big_from_u64(7)), big_pow(Bs[p], 1 + rnd() % 60), big_pow(As[p], 1 + rnd() % (M + 2))};
        Big vp = v; big_add_assign(vp, big_from_u64(1)); probes.push_back(vp);
        Big vh = v; big_divmod_small(vh, 2 + (uint32_t)(rnd() % 3)); probes.push_back(vh);
        for (const Big& x : probes) {
          auto f = inverse_index(x, M, Bs[p], As[p]);
          auto g = inverse_index_reference(x, M, Bs[p], As[p]);
          EXPECT(f == g, "fast!=reference B=" << Bs[p] << " A=" << As[p] << " M=" << M << " k=" << k);
        }
      }
    }
}

// primes: classify against a sieve, known primes / strong pseudoprimes, near/next/prev against brute force
static void prime_tests() {
  const int LIM = 60000;
  std::vector<char> sv(LIM + 1, 1);
  sv[0] = sv[1] = 0;
  for (int i = 2; i * i <= LIM; ++i) if (sv[i]) for (int j = i * i; j <= LIM; j += i) sv[j] = 0;
  for (int n = 0; n <= LIM; ++n) {
    PrimeInfo pi = classify(big_from_u64(n));
    bool isp = pi.kind == KIND_PRIME || pi.kind == KIND_PROBABLE;
    EXPECT(isp == (sv[n] != 0), "classify(" << n << ")");
  }
  auto kind = [](const char* s) { return classify(big_from_string(s)).kind; };
  EXPECT(kind("2305843009213693951") == KIND_PRIME, "2^61-1");
  EXPECT(kind("18446744073709551557") == KIND_PRIME, "2^64-59");
  EXPECT(kind("618970019642690137449562111") == KIND_PROBABLE, "2^89-1 is above the proof limit");
  EXPECT(kind("147573952589676412927") == KIND_COMPOSITE, "2^67-1");
  EXPECT(kind("3215031751") == KIND_COMPOSITE, "strong pseudoprime to 2,3,5,7");
  EXPECT(kind("3825123056546413051") == KIND_COMPOSITE, "strong pseudoprime");
  EXPECT(kind("318665857834031151167461") == KIND_COMPOSITE, "needs base 41");
  EXPECT(kind("3317044064679887385961981") == KIND_PROBABLE, "beyond the proof limit");
  const uint64_t as[] = {4, 10, 21, 63, 225, 1029, 9261, 11907, 50625};
  for (uint64_t a : as) {
    NearScan sc = scan_near(big_from_u64(a), 150);
    std::vector<std::pair<int64_t, uint64_t>> expect;
    for (int64_t d = -150; d <= 150; ++d) {
      int64_t x = static_cast<int64_t>(a) + d;
      if (d != 0 && x >= 2 && sv[x]) expect.push_back({d, static_cast<uint64_t>(x)});
    }
    bool same = sc.found.size() == expect.size();
    for (size_t i = 0; same && i < expect.size(); ++i)
      same = sc.found[i].first == expect[i].first && big_to_string(sc.found[i].second) == std::to_string(expect[i].second);
    EXPECT(same, "scan_near a=" << a);
    auto nx = next_prime(big_from_u64(a)), pv = prev_prime(big_from_u64(a));
    int64_t ne = 0, pe = 0;
    for (int64_t x = static_cast<int64_t>(a) + 1; x <= LIM; ++x) if (sv[x]) { ne = x; break; }
    for (int64_t x = static_cast<int64_t>(a) - 1; x >= 2; --x) if (sv[x]) { pe = x; break; }
    EXPECT(nx && static_cast<int64_t>(a + nx->first) == ne, "next_prime a=" << a);
    EXPECT(pv && static_cast<int64_t>(a - pv->first) == pe, "prev_prime a=" << a);
  }
}

static int golden(const std::string& path) {
  std::ifstream in(path);
  if (!in) { std::cerr << "cannot open " << path << "\n"; return -1; }
  std::string line;
  int n = 0;
  while (std::getline(in, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream ss(line);
    std::string op, M, B, A, arg, exp;
    ss >> op >> M >> B >> A >> arg >> exp;
    uint64_t m = std::stoull(M), b = std::stoull(B), a = std::stoull(A);
    std::string got;
    if (op == "term") got = big_to_string(term(std::stoull(arg), m, b, a));
    else if (op == "sum") got = big_to_string(prefix_sum(std::stoull(arg), m, b, a));
    else if (op == "index") {
      auto k = inverse_index(big_from_string(arg), m, b, a);
      got = k ? std::to_string(*k) : "none";
    } else { EXPECT(false, "unknown op " << op); continue; }
    EXPECT(got == exp, op << " M=" << M << " B=" << B << " A=" << A << " arg=" << arg.substr(0, 40));
    ++n;
  }
  return n;
}

int main(int argc, char** argv) {
  unit_tests();
  prime_tests();
  division_tests();
  inverse_tests();
  int n = argc > 1 ? golden(argv[1]) : 0;
  if (n < 0) return 2;
  std::cout << "golden vectors checked: " << n << ", failures: " << failures << "\n";
  return failures ? 1 : 0;
}
