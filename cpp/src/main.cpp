// expseq CLI:  expseq [-M m] [-B b] [-A a] term K | sum N | index VALUE | seq N
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "expseq/expseq.hpp"

static uint64_t parse_u64(const std::string& s) {
  if (s.empty() || s.find_first_not_of("0123456789") != std::string::npos)
    throw std::invalid_argument("expected a non-negative integer, got '" + s + "'");
  return std::stoull(s);
}

int main(int argc, char** argv) {
  uint64_t M = 3, B = 45, A = 5;
  std::vector<std::string> pos;
  try {
    for (int i = 1; i < argc; ++i) {
      std::string a = argv[i];
      if (a == "-h" || a == "--help") {
        std::cout << "usage: expseq [-M m] [-B b] [-A a] term K | sum N | index VALUE | seq N\n"
                     "  a_k = B^(q+1) * A^(r+1), q,r = divmod(k-1, M); defaults M=3 B=45 A=5\n";
        return 0;
      }
      if ((a == "-M" || a == "-B" || a == "-A") && i + 1 < argc) {
        uint64_t v = parse_u64(argv[++i]);
        (a == "-M" ? M : a == "-B" ? B : A) = v;
      } else {
        pos.push_back(a);
      }
    }
    if (pos.size() != 2) {
      std::cerr << "usage: expseq [-M m] [-B b] [-A a] term K | sum N | index VALUE | seq N\n";
      return 2;
    }
    const std::string& cmd = pos[0];
    if (cmd == "term") {
      std::cout << expseq::big_to_string(expseq::term(parse_u64(pos[1]), M, B, A)) << "\n";
    } else if (cmd == "sum") {
      std::cout << expseq::big_to_string(expseq::prefix_sum(parse_u64(pos[1]), M, B, A)) << "\n";
    } else if (cmd == "index") {
      auto k = expseq::inverse_index(expseq::big_from_string(pos[1]), M, B, A);
      if (k) std::cout << *k << "\n"; else std::cout << "none\n";
    } else if (cmd == "seq") {
      uint64_t n = parse_u64(pos[1]);
      expseq::check_params(M, B, A);
      expseq::Big row = expseq::big_from_u64(1), cur;
      for (uint64_t k = 0; k < n; ++k) {
        if (k % M == 0) { expseq::big_mul_small(row, (uint32_t)B); cur = row; expseq::big_mul_small(cur, (uint32_t)A); }
        else expseq::big_mul_small(cur, (uint32_t)A);
        std::cout << expseq::big_to_string(cur) << "\n";
      }
    } else {
      std::cerr << "unknown command: " << cmd << "\n";
      return 2;
    }
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 2;
  }
  return 0;
}
