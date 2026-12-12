// Minimal arbitrary-precision unsigned integer (header-only, no dependencies).
// Used by default so the library builds anywhere (e.g. Termux) without Boost.
// Schoolbook multiplication: fine up to ~10^5 digits; use Boost/GMP beyond that.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

namespace expseq {

class BigUInt {
 public:
  using Limb = uint32_t;
  BigUInt() = default;
  BigUInt(uint64_t v) {
    while (v) { d_.push_back(static_cast<Limb>(v)); v >>= 32; }
  }

  bool is_zero() const { return d_.empty(); }
  bool is_one() const { return d_.size() == 1 && d_[0] == 1; }

  std::size_t bit_length() const {
    if (d_.empty()) return 0;
    std::size_t bits = (d_.size() - 1) * 32;
    for (Limb t = d_.back(); t; t >>= 1) ++bits;
    return bits;
  }

  void mul_small(uint32_t m) {
    if (m == 0) { d_.clear(); return; }
    uint64_t carry = 0;
    for (auto& l : d_) {
      uint64_t p = static_cast<uint64_t>(l) * m + carry;
      l = static_cast<Limb>(p);
      carry = p >> 32;
    }
    if (carry) d_.push_back(static_cast<Limb>(carry));
  }

  void add_small(uint32_t v) {
    uint64_t carry = v;
    for (auto& l : d_) {
      if (!carry) break;
      uint64_t s = static_cast<uint64_t>(l) + carry;
      l = static_cast<Limb>(s);
      carry = s >> 32;
    }
    if (carry) d_.push_back(static_cast<Limb>(carry));
  }

  // In-place quotient; returns remainder.
  uint32_t divmod_small(uint32_t dv) {
    uint64_t rem = 0;
    for (std::size_t i = d_.size(); i-- > 0;) {
      uint64_t cur = (rem << 32) | d_[i];
      d_[i] = static_cast<Limb>(cur / dv);
      rem = cur % dv;
    }
    trim();
    return static_cast<uint32_t>(rem);
  }

  uint32_t mod_small(uint32_t dv) const {
    uint64_t rem = 0;
    for (std::size_t i = d_.size(); i-- > 0;) rem = ((rem << 32) | d_[i]) % dv;
    return static_cast<uint32_t>(rem);
  }

  void add_assign(const BigUInt& o) {
    if (d_.size() < o.d_.size()) d_.resize(o.d_.size(), 0);
    uint64_t carry = 0;
    for (std::size_t i = 0; i < d_.size(); ++i) {
      uint64_t s = static_cast<uint64_t>(d_[i]) + (i < o.d_.size() ? o.d_[i] : 0) + carry;
      d_[i] = static_cast<Limb>(s);
      carry = s >> 32;
      if (!carry && i >= o.d_.size()) break;
    }
    if (carry) d_.push_back(static_cast<Limb>(carry));
  }

  // Requires a >= b.
  static BigUInt sub(const BigUInt& a, const BigUInt& b) {
    BigUInt r;
    r.d_.resize(a.d_.size());
    int64_t borrow = 0;
    for (std::size_t i = 0; i < a.d_.size(); ++i) {
      int64_t s = static_cast<int64_t>(a.d_[i]) - (i < b.d_.size() ? b.d_[i] : 0) - borrow;
      if (s < 0) { s += (int64_t(1) << 32); borrow = 1; } else { borrow = 0; }
      r.d_[i] = static_cast<Limb>(s);
    }
    r.trim();
    return r;
  }

  static BigUInt mul(const BigUInt& a, const BigUInt& b) {
    BigUInt r;
    if (a.is_zero() || b.is_zero()) return r;
    r.d_.assign(a.d_.size() + b.d_.size(), 0);
    for (std::size_t i = 0; i < a.d_.size(); ++i) {
      uint64_t ai = a.d_[i], carry = 0;
      if (!ai) continue;
      for (std::size_t j = 0; j < b.d_.size(); ++j) {
        uint64_t cur = static_cast<uint64_t>(r.d_[i + j]) + ai * b.d_[j] + carry;
        r.d_[i + j] = static_cast<Limb>(cur);
        carry = cur >> 32;
      }
      r.d_[i + b.d_.size()] = static_cast<Limb>(carry);
    }
    r.trim();
    return r;
  }

  // Three-way comparison: -1, 0, 1.
  int cmp(const BigUInt& o) const {
    if (d_.size() != o.d_.size()) return d_.size() < o.d_.size() ? -1 : 1;
    for (std::size_t i = d_.size(); i-- > 0;)
      if (d_[i] != o.d_[i]) return d_[i] < o.d_[i] ? -1 : 1;
    return 0;
  }

  // Knuth algorithm D (schoolbook): a = q*b + r, 0 <= r < b. Cost O(len(q) * len(b)).
  static void divmod(const BigUInt& a, const BigUInt& b, BigUInt& q, BigUInt& r) {
    if (b.is_zero()) throw std::invalid_argument("division by zero");
    if (a.cmp(b) < 0) { BigUInt rr = a; q = BigUInt(); r = std::move(rr); return; }
    if (b.d_.size() == 1) {
      BigUInt qq = a;
      uint32_t rem = qq.divmod_small(b.d_[0]);
      q = std::move(qq); r = BigUInt(rem);
      return;
    }
    const std::size_t n = b.d_.size(), m = a.d_.size() - n;
    int s = 0;
    for (Limb t = b.d_.back(); !(t & 0x80000000u); t <<= 1) ++s;
    std::vector<Limb> v(n), u(a.d_.size() + 1);
    for (std::size_t i = n - 1; i > 0; --i)
      v[i] = static_cast<Limb>((b.d_[i] << s) | (s ? (b.d_[i - 1] >> (32 - s)) : 0));
    v[0] = b.d_[0] << s;
    u[a.d_.size()] = s ? (a.d_.back() >> (32 - s)) : 0;
    for (std::size_t i = a.d_.size() - 1; i > 0; --i)
      u[i] = static_cast<Limb>((a.d_[i] << s) | (s ? (a.d_[i - 1] >> (32 - s)) : 0));
    u[0] = a.d_[0] << s;

    const uint64_t BASE = uint64_t(1) << 32;
    std::vector<Limb> qd(m + 1, 0);
    for (std::size_t j = m + 1; j-- > 0;) {
      uint64_t num = (static_cast<uint64_t>(u[j + n]) << 32) | u[j + n - 1];
      uint64_t qhat = num / v[n - 1], rhat = num % v[n - 1];
      while (qhat >= BASE || qhat * v[n - 2] > ((rhat << 32) | u[j + n - 2])) {
        --qhat;
        rhat += v[n - 1];
        if (rhat >= BASE) break;
      }
      int64_t borrow = 0;
      uint64_t carry = 0;
      for (std::size_t i = 0; i < n; ++i) {
        uint64_t p = qhat * v[i] + carry;
        carry = p >> 32;
        int64_t t = static_cast<int64_t>(u[i + j]) - borrow - static_cast<int64_t>(p & 0xFFFFFFFFull);
        u[i + j] = static_cast<Limb>(t);
        borrow = t < 0 ? 1 : 0;
      }
      int64_t t = static_cast<int64_t>(u[j + n]) - borrow - static_cast<int64_t>(carry);
      u[j + n] = static_cast<Limb>(t);
      if (t < 0) {  // qhat was one too large: add the divisor back
        --qhat;
        uint64_t c = 0;
        for (std::size_t i = 0; i < n; ++i) {
          uint64_t sum = static_cast<uint64_t>(u[i + j]) + v[i] + c;
          u[i + j] = static_cast<Limb>(sum);
          c = sum >> 32;
        }
        u[j + n] += static_cast<Limb>(c);
      }
      qd[j] = static_cast<Limb>(qhat);
    }
    BigUInt qq, rr;
    qq.d_ = std::move(qd);
    qq.trim();
    rr.d_.assign(n, 0);
    for (std::size_t i = 0; i < n; ++i)
      rr.d_[i] = static_cast<Limb>((u[i] >> s) | (s ? (static_cast<uint64_t>(u[i + 1]) << (32 - s)) : 0));
    rr.trim();
    q = std::move(qq);
    r = std::move(rr);
  }

  std::string to_string() const {
    if (d_.empty()) return "0";
    BigUInt t = *this;
    std::vector<uint32_t> chunks;
    while (!t.is_zero()) chunks.push_back(t.divmod_small(1000000000u));
    std::string s = std::to_string(chunks.back());
    char buf[16];
    for (std::size_t i = chunks.size() - 1; i-- > 0;) {
      std::snprintf(buf, sizeof buf, "%09u", static_cast<unsigned>(chunks[i]));
      s += buf;
    }
    return s;
  }

  static BigUInt from_string(const std::string& s) {
    if (s.empty()) throw std::invalid_argument("empty number");
    for (char c : s)
      if (c < '0' || c > '9') throw std::invalid_argument("not a non-negative decimal integer");
    BigUInt r;
    std::size_t pos = 0, first = s.size() % 9;
    if (first == 0) first = 9;
    while (pos < s.size()) {
      std::size_t len = (pos == 0) ? first : 9;
      uint32_t chunk = 0, mult = 1;
      for (std::size_t i = 0; i < len; ++i) { chunk = chunk * 10 + (s[pos + i] - '0'); mult *= 10; }
      r.mul_small(mult);
      r.add_small(chunk);
      pos += len;
    }
    return r;
  }

  friend bool operator==(const BigUInt& a, const BigUInt& b) { return a.d_ == b.d_; }

 private:
  void trim() { while (!d_.empty() && d_.back() == 0) d_.pop_back(); }
  std::vector<Limb> d_;  // little-endian, no leading zero limbs; zero == empty
};

}  // namespace expseq
