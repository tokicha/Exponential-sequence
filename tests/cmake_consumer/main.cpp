// Built by CI against an *installed* expseq package: proves find_package(expseq) + expseq::expseq work.
#include <iostream>
#include "expseq/expseq.hpp"
#include "expseq/primes.hpp"

int main() {
  std::cout << expseq::big_to_string(expseq::prefix_sum(5, 3)) << "\n";   // 67725
  return expseq::next_prime(expseq::term(1, 3)) ? 0 : 1;
}
