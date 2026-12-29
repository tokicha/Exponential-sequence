// Exact sequence table + CSV export + benchmark (arbitrary precision).
//   A_k = B^ceil(k/M) * A^(((k-1) mod M)+1)
// Usage: engine [M=37] [N=77] [B=3] [A=7] [iterations=2000]
// Build: c++ -std=c++17 -O2 -Icpp/include cpp/src/engine.cpp -o engine
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "expseq/expseq.hpp"
using namespace expseq;

// One small multiplication per term; calls f(k, ceil(k/M), ((k-1) mod M)+1, value).
template <class F>
static void for_each_term(uint64_t N, uint64_t M, uint64_t B, uint64_t A, F f) {
  Big row = big_from_u64(1), cur;
  for (uint64_t k = 1; k <= N; ++k) {
    uint64_t q = (k - 1) / M, r = (k - 1) % M;
    if (r == 0) {
      big_mul_small(row, static_cast<uint32_t>(B));
      cur = row;
      big_mul_small(cur, static_cast<uint32_t>(A));
    } else {
      big_mul_small(cur, static_cast<uint32_t>(A));
    }
    f(k, q + 1, r + 1, cur);
  }
}

int main(int argc, char** argv) {
  uint64_t M = 37, N = 77, B = 3, A = 7, iterations = 2000;
  try {
    if (argc > 1) M = std::stoull(argv[1]);
    if (argc > 2) N = std::stoull(argv[2]);
    if (argc > 3) B = std::stoull(argv[3]);
    if (argc > 4) A = std::stoull(argv[4]);
    if (argc > 5) iterations = std::stoull(argv[5]);
    check_params(M, B, A);
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\nusage: engine [M=37] [N=77] [B=3] [A=7] [iterations=2000]\n";
    return 2;
  }

  std::cout << "======================================\n"
            << "   SEQUENCE OUTPUT (M = " << M << ", N = " << N << ", B = " << B << ", A = " << A << ")\n"
            << "   exact arbitrary-precision integers\n"
            << "======================================\n"
            << std::setw(5) << "k" << std::setw(8) << "Exp1" << std::setw(8) << "Exp2" << "  A_k Value\n"
            << "--------------------------------------\n";
  const std::string csv_name = "exponential_sequence_engine_output.csv";
  std::ofstream csv(csv_name);
  csv << "k,Exp1_Ceil,Exp2_Mod,A_k_Value_exact\n";
  uint64_t one_pass = 0;
  for_each_term(N, M, B, A, [&](uint64_t k, uint64_t e1, uint64_t e2, const Big& v) {
    std::string s = big_to_string(v);
    std::cout << std::setw(5) << k << std::setw(8) << e1 << std::setw(8) << e2 << "  " << s << "\n";
    csv << k << "," << e1 << "," << e2 << "," << s << "\n";
    one_pass += big_mod_small(v, CHECK_PRIME);
  });
  std::cout << "--------------------------------------\n";
  csv.close();
  std::cout << "[Export] Saved to " << csv_name << "\n\n"
            << "Would you like to run the performance benchmark? (y/n): " << std::flush;
  std::string ans;
  if (!std::getline(std::cin, ans) || (ans != "y" && ans != "Y")) return 0;

  std::cout << "\n[Benchmark] " << iterations << " iterations x " << N << " terms (exact big integers)\n";
  uint64_t checksum = 0;
  auto t0 = std::chrono::steady_clock::now();
  for (uint64_t it = 0; it < iterations; ++it)
    for_each_term(N, M, B, A, [&](uint64_t, uint64_t, uint64_t, const Big& v) {
      checksum += big_mod_small(v, CHECK_PRIME);   // summed, so passes can never cancel out
    });
  double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
  double terms = static_cast<double>(iterations) * static_cast<double>(N);
  std::cout << "========================================\n"
            << " Total Execution Time: " << std::fixed << std::setprecision(0) << us << " us\n"
            << " Average Time per Term: " << std::setprecision(4) << (terms ? us / terms : 0.0) << " us/term\n"
            << " Checksum (sum of a_k mod " << CHECK_PRIME << "): " << checksum << "\n"
            << " Self-check (= iterations x one pass): "
            << (checksum == iterations * one_pass ? "OK" : "MISMATCH") << "\n"
            << "========================================\n";
  return checksum == iterations * one_pass ? 0 : 1;
}
