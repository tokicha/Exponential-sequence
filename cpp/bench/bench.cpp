// Same flags/TSV format as the Python and JS benchmarks.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "expseq/expseq.hpp"
using namespace expseq;
using Clock = std::chrono::steady_clock;

template <class F>
static void time_ms(F fn, int repeats, double& mn, double& med) {
  fn();  // warmup
  std::vector<double> s;
  for (int i = 0; i < repeats; ++i) {
    auto t0 = Clock::now();
    fn();
    s.push_back(std::chrono::duration<double, std::milli>(Clock::now() - t0).count());
  }
  std::sort(s.begin(), s.end());
  mn = s.front();
  med = s[s.size() / 2];
}

int main(int argc, char** argv) {
  std::string ns = "1000,10000,100000";
  uint64_t M = 3, B = 45, A = 5, loop_limit = 20000;
  int repeats = 5;
  for (int i = 1; i + 1 < argc; i += 2) {
    std::string k = argv[i], v = argv[i + 1];
    if (k == "--n") ns = v;
    else if (k == "--m") M = std::stoull(v);
    else if (k == "--b") B = std::stoull(v);
    else if (k == "--a") A = std::stoull(v);
    else if (k == "--repeats") repeats = std::stoi(v);
    else if (k == "--loop-limit") loop_limit = std::stoull(v);
  }
  std::stringstream ss(ns);
  std::string tok;
  while (std::getline(ss, tok, ',')) {
    uint64_t n = std::stoull(tok);
    double mn, md;
    Big v;
    time_ms([&] { v = prefix_sum(n, M, B, A); }, repeats, mn, md);
    uint32_t chk = big_mod_small(v, CHECK_PRIME);
    std::printf("cpp\tclosed\t%llu\t%llu\t%llu\t%llu\t%.3f\t%.3f\t%u\n", (unsigned long long)n,
                (unsigned long long)M, (unsigned long long)B, (unsigned long long)A, mn, md, chk);
    if (n <= loop_limit) {
      Big v2;
      time_ms([&] { v2 = sum_loop(n, M, B, A); }, std::max(1, repeats / 2), mn, md);
      if (!(v2 == v)) { std::fprintf(stderr, "closed form disagrees with loop\n"); return 1; }
      std::printf("cpp\tloop\t%llu\t%llu\t%llu\t%llu\t%.3f\t%.3f\t%u\n", (unsigned long long)n,
                  (unsigned long long)M, (unsigned long long)B, (unsigned long long)A, mn, md,
                  big_mod_small(v2, CHECK_PRIME));
    }
    Big t = term(n, M, B, A);
    std::optional<uint64_t> k;
    time_ms([&] { k = inverse_index(t, M, B, A); }, repeats, mn, md);
    std::printf("cpp\tindex\t%llu\t%llu\t%llu\t%llu\t%.3f\t%.3f\t%llu\n", (unsigned long long)n,
                (unsigned long long)M, (unsigned long long)B, (unsigned long long)A, mn, md,
                (unsigned long long)(k ? *k : 0));
    if (n <= loop_limit) {
      std::optional<uint64_t> k2;
      time_ms([&] { k2 = inverse_index_reference(t, M, B, A); }, std::max(1, repeats / 2), mn, md);
      if (k2 != k) { std::fprintf(stderr, "fast inverse disagrees with reference\n"); return 1; }
      std::printf("cpp\tindex_ref\t%llu\t%llu\t%llu\t%llu\t%.3f\t%.3f\t%llu\n", (unsigned long long)n,
                  (unsigned long long)M, (unsigned long long)B, (unsigned long long)A, mn, md,
                  (unsigned long long)(k2 ? *k2 : 0));
    }
  }
  return 0;
}
