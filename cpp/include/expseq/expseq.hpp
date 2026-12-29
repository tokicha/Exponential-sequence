// Exponential-sequence (C++17, header-only).
//   a_k = B^(q+1) * A^(r+1),  q, r = divmod(k-1, M),  k >= 1
// Big-integer backend: built-in BigUInt (default) or Boost.Multiprecision
// cpp_int when compiled with -DEXPSEQ_USE_BOOST.
#pragma once
#include <cmath>
#include <cstdint>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>

#ifdef EXPSEQ_USE_BOOST
#include <boost/multiprecision/cpp_int.hpp>
#else
#include "bigint.hpp"
#endif

namespace expseq {

constexpr uint32_t CHECK_PRIME = 4294967291u;  // largest prime < 2^32

// ---------------------------------------------------------------- backend adapter
#ifdef EXPSEQ_USE_BOOST
using Big = boost::multiprecision::cpp_int;
inline Big big_from_u64(uint64_t v) { return Big(v); }
inline Big big_from_string(const std::string& s) {
  if (s.empty()) throw std::invalid_argument("empty number");
  for (char c : s)
    if (c < '0' || c > '9') throw std::invalid_argument("not a non-negative decimal integer");
  // Boost reads a string with a leading '0' as OCTAL ("010" == 8, "089" throws): strip leading zeros so it is always decimal.
  std::size_t first = 0;
  while (first + 1 < s.size() && s[first] == '0') ++first;
  return Big(s.substr(first));
}
inline std::string big_to_string(const Big& x) { return x.str(); }
inline Big big_mul(const Big& a, const Big& b) { return a * b; }
inline Big big_sub(const Big& a, const Big& b) { return a - b; }
inline void big_add_assign(Big& a, const Big& b) { a += b; }
inline void big_mul_small(Big& a, uint32_t m) { a *= m; }
inline uint32_t big_divmod_small(Big& a, uint32_t d) {
  Big q, r;
  boost::multiprecision::divide_qr(a, Big(d), q, r);
  a = std::move(q);
  return r.convert_to<uint32_t>();
}
inline uint32_t big_mod_small(const Big& a, uint32_t d) { return static_cast<uint32_t>(a % d); }
inline void big_divmod(const Big& a, const Big& b, Big& q, Big& r) { boost::multiprecision::divide_qr(a, b, q, r); }
inline bool big_less(const Big& a, const Big& b) { return a < b; }
inline bool big_is_zero(const Big& a) { return a == 0; }
inline bool big_is_one(const Big& a) { return a == 1; }
inline std::size_t big_bit_length(const Big& a) { return a == 0 ? 0 : boost::multiprecision::msb(a) + 1; }
#else
using Big = BigUInt;
inline Big big_from_u64(uint64_t v) { return Big(v); }
inline Big big_from_string(const std::string& s) { return Big::from_string(s); }
inline std::string big_to_string(const Big& x) { return x.to_string(); }
inline Big big_mul(const Big& a, const Big& b) { return Big::mul(a, b); }
inline Big big_sub(const Big& a, const Big& b) { return Big::sub(a, b); }
inline void big_add_assign(Big& a, const Big& b) { a.add_assign(b); }
inline void big_mul_small(Big& a, uint32_t m) { a.mul_small(m); }
inline uint32_t big_divmod_small(Big& a, uint32_t d) { return a.divmod_small(d); }
inline uint32_t big_mod_small(const Big& a, uint32_t d) { return a.mod_small(d); }
inline void big_divmod(const Big& a, const Big& b, Big& q, Big& r) { Big::divmod(a, b, q, r); }
inline bool big_less(const Big& a, const Big& b) { return a.cmp(b) < 0; }
inline bool big_is_zero(const Big& a) { return a.is_zero(); }
inline bool big_is_one(const Big& a) { return a.is_one(); }
inline std::size_t big_bit_length(const Big& a) { return a.bit_length(); }
#endif

// ---------------------------------------------------------------- helpers
// base^exp by left-to-right square-and-multiply (multiply step is a cheap small-mul).
inline Big big_pow(uint32_t base, uint64_t exp) {
  Big r = big_from_u64(1);
  if (exp == 0) return r;
  int top = 63;
  while (!((exp >> top) & 1)) --top;
  for (int bit = top; bit >= 0; --bit) {
    if (!big_is_one(r)) r = big_mul(r, r);
    if ((exp >> bit) & 1) big_mul_small(r, base);
  }
  return r;
}

inline void check_params(uint64_t M, uint64_t B, uint64_t A) {
  if (M < 1) throw std::invalid_argument("M must be >= 1");
  if (B < 2 || B >= (uint64_t(1) << 32)) throw std::invalid_argument("B must satisfy 2 <= B < 2^32");
  if (A < 2 || A >= (uint64_t(1) << 32)) throw std::invalid_argument("A must satisfy 2 <= A < 2^32");
}

// x^1 + ... + x^n  (0 for n == 0)
inline Big geo(uint32_t x, uint64_t n) {
  Big r = big_sub(big_pow(x, n + 1), big_from_u64(x));
  big_divmod_small(r, x - 1);
  return r;
}

// ---------------------------------------------------------------- public API
inline Big term(uint64_t k, uint64_t M, uint64_t B = 45, uint64_t A = 5) {
  check_params(M, B, A);
  if (k < 1) throw std::invalid_argument("k must be >= 1");
  uint64_t q = (k - 1) / M, r = (k - 1) % M;
  return big_mul(big_pow(static_cast<uint32_t>(B), q + 1), big_pow(static_cast<uint32_t>(A), r + 1));
}

// Closed form, O(1) big-number operations.
inline Big prefix_sum(uint64_t N, uint64_t M, uint64_t B = 45, uint64_t A = 5) {
  check_params(M, B, A);
  uint64_t q = N / M, r = N % M;
  Big total = big_mul(geo(static_cast<uint32_t>(A), M), geo(static_cast<uint32_t>(B), q));
  if (r) big_add_assign(total, big_mul(big_pow(static_cast<uint32_t>(B), q + 1), geo(static_cast<uint32_t>(A), r)));
  return total;
}

// O(N) baseline / test oracle: one small multiplication per term.
inline Big sum_loop(uint64_t N, uint64_t M, uint64_t B = 45, uint64_t A = 5) {
  check_params(M, B, A);
  Big total, row = big_from_u64(1), cur;
  for (uint64_t k = 0; k < N; ++k) {
    if (k % M == 0) {
      big_mul_small(row, static_cast<uint32_t>(B));
      cur = row;
      big_mul_small(cur, static_cast<uint32_t>(A));
    } else {
      big_mul_small(cur, static_cast<uint32_t>(A));
    }
    big_add_assign(total, cur);
  }
  return total;
}

// If w == A^j with 1 <= j <= M return the index of B^i * A^j.
inline std::optional<uint64_t> match_row(Big w, uint64_t i, uint64_t M, uint32_t A) {
  uint64_t j = 0;
  while (j <= M && big_mod_small(w, A) == 0) {
    big_divmod_small(w, A);
    ++j;
  }
  if (big_is_one(w) && j >= 1 && j <= M) return (i - 1) * M + j;
  return std::nullopt;
}

// True iff every prime factor of b also divides a (then rows may repeat values).
inline bool shares_all_primes(uint64_t b, uint64_t a) {
  for (;;) {
    uint64_t g = std::gcd(b, a);
    if (g == 1) return b == 1;
    b /= g;
  }
}

// Slow oracle: peel B off one factor at a time. O(log value) big divisions.
inline std::optional<uint64_t> inverse_index_reference(Big cur, uint64_t M, uint64_t B = 45, uint64_t A = 5) {
  check_params(M, B, A);
  if (big_is_zero(cur)) return std::nullopt;
  uint64_t i = 0;
  for (;;) {
    if (big_divmod_small(cur, static_cast<uint32_t>(B)) != 0) return std::nullopt;
    ++i;
    if (auto k = match_row(cur, i, M, static_cast<uint32_t>(A))) return k;
  }
}

// Smallest k with term(k) == value, or nullopt.
// The bit length pins the row to a small window: one big division by B^i_lo, then cheap
// small divisions, instead of one big division per row.
inline std::optional<uint64_t> inverse_index(const Big& value, uint64_t M, uint64_t B = 45, uint64_t A = 5) {
  check_params(M, B, A);
  if (big_is_zero(value)) return std::nullopt;
  const double lb = std::log2(static_cast<double>(B)), la = std::log2(static_cast<double>(A));
  double lo = std::floor((static_cast<double>(big_bit_length(value)) - 1.0 - static_cast<double>(M) * la) / lb) - 1.0;
  uint64_t i = lo < 1.0 ? 1 : static_cast<uint64_t>(lo);
  Big w, rem;
  big_divmod(value, big_pow(static_cast<uint32_t>(B), i), w, rem);
  if (!big_is_zero(rem)) return std::nullopt;
  const uint32_t b32 = static_cast<uint32_t>(B), a32 = static_cast<uint32_t>(A);
  if (!shares_all_primes(B, A)) {
    while (big_mod_small(w, b32) == 0) {
      big_divmod_small(w, b32);
      ++i;
    }
    return match_row(w, i, M, a32);
  }
  for (;;) {
    if (auto k = match_row(w, i, M, a32)) return k;
    if (big_mod_small(w, b32) != 0) return std::nullopt;
    big_divmod_small(w, b32);
    ++i;
  }
}

}  // namespace expseq
