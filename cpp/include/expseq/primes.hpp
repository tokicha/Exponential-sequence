// Prime tools for sequence terms (C++17). Mirrors python/src/exponential_sequence/primes.py exactly.
//
// Miller-Rabin with the 13 prime bases 2..41 is deterministic for n < 3317044064679887385961981 (about 3.3e24);
// above that the answer is "probably prime". Works on any size but is meant for up to ~300 digits.
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "expseq.hpp"

namespace expseq {

inline constexpr uint32_t SMALL_PRIMES[15] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47};
inline constexpr uint32_t MR_BASES[13] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41};
inline const char* const DETERMINISTIC_BELOW = "3317044064679887385961981";
inline constexpr uint64_t SEARCH_LIMIT = 100000;

inline Big mulmod(const Big& a, const Big& b, const Big& n) {
  Big q, r;
  big_divmod(big_mul(a, b), n, q, r);
  return r;
}

// Miller-Rabin for odd n > 47 with no factor in SMALL_PRIMES.
inline bool miller_rabin(const Big& n) {
  const Big one = big_from_u64(1), nm1 = big_sub(n, one);
  Big d = nm1;
  unsigned s = 0;
  while (big_mod_small(d, 2) == 0) { big_divmod_small(d, 2); ++s; }
  std::vector<uint8_t> bits;                      // bits of d, least significant first
  for (Big t = d; !big_is_zero(t);) bits.push_back(static_cast<uint8_t>(big_divmod_small(t, 2)));
  for (uint32_t a : MR_BASES) {
    Big x = one;
    for (size_t i = bits.size(); i-- > 0;) {      // x = a^d mod n
      x = mulmod(x, x, n);
      if (bits[i]) { big_mul_small(x, a); Big q, r; big_divmod(x, n, q, r); x = r; }
    }
    if (x == one || x == nm1) continue;
    bool composite = true;
    for (unsigned r = 1; r < s; ++r) {
      x = mulmod(x, x, n);
      if (x == nm1) { composite = false; break; }
    }
    if (composite) return false;
  }
  return true;
}

enum PrimeKind { KIND_SMALL = 0, KIND_PRIME = 1, KIND_PROBABLE = 2, KIND_COMPOSITE = 3 };
struct PrimeInfo { PrimeKind kind; uint32_t factor; };   // factor = smallest small prime factor, or 0

inline PrimeInfo classify(const Big& n) {
  if (big_bit_length(n) <= 1) return {KIND_SMALL, 0};
  for (uint32_t p : SMALL_PRIMES)
    if (big_mod_small(n, p) == 0) {
      if (big_bit_length(n) <= 6 && std::stoull(big_to_string(n)) == p) return {KIND_PRIME, 0};
      return {KIND_COMPOSITE, p};
    }
  if (!miller_rabin(n)) return {KIND_COMPOSITE, 0};
  return {big_less(n, big_from_string(DETERMINISTIC_BELOW)) ? KIND_PRIME : KIND_PROBABLE, 0};
}

// Is a+d (= x) prime? res[i] = a mod SMALL_PRIMES[i]; `tested` counts full Miller-Rabin runs.
inline bool cand_is_prime(const Big& x, const std::vector<uint32_t>& res, int64_t d, uint64_t& tested) {
  if (big_bit_length(x) <= 1) return false;   // 0 and 1 are not prime (and would loop forever in miller_rabin)
  if (big_bit_length(x) <= 6) {
    uint64_t v = std::stoull(big_to_string(x));
    for (uint32_t p : SMALL_PRIMES) if (v == p) return true;
  }
  for (size_t i = 0; i < 15; ++i) {
    int64_t p = SMALL_PRIMES[i], m = (static_cast<int64_t>(res[i]) + d) % p;
    if (m < 0) m += p;
    if (m == 0) return false;
  }
  ++tested;
  return miller_rabin(x);
}

// x = a + d; false when x < 2.
inline bool offset_value(const Big& a, int64_t d, Big& x) {
  if (d >= 0) { x = a; big_add_assign(x, big_from_u64(static_cast<uint64_t>(d))); return true; }
  uint64_t m = static_cast<uint64_t>(-d);
  if (big_bit_length(a) <= 63 && std::stoull(big_to_string(a)) < m + 2) return false;
  x = big_sub(a, big_from_u64(m));
  return true;
}

inline std::vector<uint32_t> residues(const Big& a) {
  std::vector<uint32_t> res;
  for (uint32_t p : SMALL_PRIMES) res.push_back(big_mod_small(a, p));
  return res;
}

struct NearScan {
  std::vector<std::pair<int64_t, Big>> found;   // (offset, prime)
  uint64_t tested = 0;
};

inline NearScan scan_near(const Big& a, uint64_t radius) {
  const auto res = residues(a);
  NearScan out;
  for (int64_t d = -static_cast<int64_t>(radius); d <= static_cast<int64_t>(radius); ++d) {
    if (d == 0) continue;
    Big x;
    if (!offset_value(a, d, x)) continue;
    if (cand_is_prime(x, res, d, out.tested)) out.found.push_back({d, x});
  }
  return out;
}

inline std::optional<std::pair<uint64_t, Big>> next_prime(const Big& a, uint64_t limit = SEARCH_LIMIT) {
  const auto res = residues(a);
  uint64_t tested = 0;
  for (uint64_t d = 1; d <= limit; ++d) {
    Big x;
    offset_value(a, static_cast<int64_t>(d), x);
    if (cand_is_prime(x, res, static_cast<int64_t>(d), tested)) return std::make_pair(d, x);
  }
  return std::nullopt;
}

inline std::optional<std::pair<uint64_t, Big>> prev_prime(const Big& a, uint64_t limit = SEARCH_LIMIT) {
  const auto res = residues(a);
  uint64_t tested = 0, maxd = limit;
  if (big_bit_length(a) <= 63) {
    uint64_t av = std::stoull(big_to_string(a));
    maxd = av >= 2 ? std::min<uint64_t>(limit, av - 2) : 0;
  }
  for (uint64_t d = 1; d <= maxd; ++d) {
    Big x;
    if (!offset_value(a, -static_cast<int64_t>(d), x)) break;
    if (cand_is_prime(x, res, -static_cast<int64_t>(d), tested)) return std::make_pair(d, x);
  }
  return std::nullopt;
}

}  // namespace expseq
