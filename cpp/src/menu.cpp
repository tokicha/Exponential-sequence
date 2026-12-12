// Interactive menu for the exact Exponential-sequence engine.
//   a_k = B^ceil(k/M) * A^(((k-1) mod M)+1)        (arbitrary precision, never overflows)
// Build: c++ -std=c++17 -O2 -Icpp/include cpp/src/menu.cpp -o menu
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "expseq/expseq.hpp"
#include "expseq/primes.hpp"
using namespace expseq;

#define EXPSEQ_VERSION "0.1.0"

namespace {

uint64_t M = 37, B = 3, A = 7;       // current parameters
bool g_eof = false;                  // input ended (Ctrl-D): leave cleanly
const uint64_t kMaxN = 20000000;
const size_t kMaxPrimeDigits = 300;   // prime tests are limited to this many digits (same limit in the Python menu)
const size_t kMaxShownPrimes = 40;     // menu limit for term/sum/index (use the CLI beyond this)

using Clock = std::chrono::steady_clock;
double ms_since(Clock::time_point t) {
  return std::chrono::duration<double, std::milli>(Clock::now() - t).count();
}

bool ask(const std::string& prompt, std::string& out) {
  std::cout << prompt << std::flush;
  if (!std::getline(std::cin, out)) { g_eof = true; return false; }
  size_t a = out.find_first_not_of(" \t\r"), b = out.find_last_not_of(" \t\r");
  out = (a == std::string::npos) ? "" : out.substr(a, b - a + 1);
  return true;
}

bool ask_yn(const std::string& prompt) {
  std::string s;
  return ask(prompt, s) && (s == "y" || s == "Y");
}

bool all_digits(const std::string& s) {
  return !s.empty() && s.find_first_not_of("0123456789") == std::string::npos;
}

// Reads a number in [lo, hi]. With a default, Enter accepts it; without, Enter cancels (returns false).
bool ask_u64(const std::string& label, uint64_t lo, uint64_t hi, uint64_t& v,
             bool has_def = false, uint64_t def = 0) {
  for (;;) {
    std::string s;
    std::string p = label + (has_def ? " [" + std::to_string(def) + "]: " : " (Enter = back): ");
    if (!ask(p, s)) return false;
    if (s.empty()) {
      if (has_def) { v = def; return true; }
      return false;
    }
    if (!all_digits(s) || s.size() > 19) { std::cout << "  Please type a whole number.\n"; continue; }
    uint64_t x = std::stoull(s);
    if (x < lo || x > hi) {
      std::cout << "  Must be between " << lo << " and " << hi << ".\n";
      continue;
    }
    v = x;
    return true;
  }
}

// Saved files go to ~/numbers_output (created on demand); falls back to the current folder.
std::string out_path(const std::string& name) {
  const char* home = std::getenv("HOME");
  std::filesystem::path dir = (home && *home) ? std::filesystem::path(home) / "numbers_output"
                                              : std::filesystem::path("numbers_output");
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  if (ec) return name;
  return (dir / name).string();
}

std::string abbreviate(const std::string& s) {
  if (s.size() <= 40) return s;
  return s.substr(0, 18) + "..." + s.substr(s.size() - 12) + " (" + std::to_string(s.size()) + " digits)";
}

void show_big(const std::string& title, const Big& v, const std::string& stub) {
  std::string s = big_to_string(v);
  if (s.size() <= 120) { std::cout << title << " = " << s << "\n"; return; }
  std::cout << title << " has " << s.size() << " digits\n"
            << "  first 40: " << s.substr(0, 40) << "\n"
            << "  last 40:  " << s.substr(s.size() - 40) << "\n";
  if (ask_yn("Save all digits to a file? (y/n): ")) {
    std::string name = out_path(stub + ".txt");
    std::ofstream(name) << s << "\n";
    std::cout << "  saved: " << name << "\n";
  }
}

// One small multiplication per term. f(k, ceil(k/M), ((k-1) mod M)+1, value)
template <class F>
void for_each_term(uint64_t n, F f) {
  Big row = big_from_u64(1), cur;
  for (uint64_t k = 1; k <= n; ++k) {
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

std::string tag() {
  return "M" + std::to_string(M) + "_B" + std::to_string(B) + "_A" + std::to_string(A);
}

// ----------------------------------------------------------------- menu actions
void do_table() {
  uint64_t n;
  if (!ask_u64("How many terms", 1, 100000, n, true, 20)) return;
  std::cout << "\n    k   e1   e2  value\n--------------------------------\n";
  std::string csv = "k,Exp1_Ceil,Exp2_Mod,A_k_Value_exact\n";
  for_each_term(n, [&](uint64_t k, uint64_t e1, uint64_t e2, const Big& v) {
    std::string s = big_to_string(v);
    std::cout << std::setw(5) << k << std::setw(5) << e1 << std::setw(5) << e2 << "  " << abbreviate(s) << "\n";
    csv += std::to_string(k) + "," + std::to_string(e1) + "," + std::to_string(e2) + "," + s + "\n";
  });
  std::cout << "--------------------------------\n";
  if (ask_yn("Save the exact table as CSV? (y/n): ")) {
    std::string name = out_path("sequence_" + tag() + "_N" + std::to_string(n) + ".csv");
    std::ofstream(name) << csv;
    std::cout << "  saved: " << name << "  (do not open in a spreadsheet: it rounds big numbers)\n";
  }
}

void do_term() {
  uint64_t k;
  if (!ask_u64("Term number k", 1, kMaxN, k)) return;
  uint64_t q = (k - 1) / M, r = (k - 1) % M;
  std::cout << "  k=" << k << ": " << B << "^" << q + 1 << " * " << A << "^" << r + 1 << "\n";
  show_big("  a_k", term(k, M, B, A), "term_" + tag() + "_k" + std::to_string(k));
}

void do_sum() {
  uint64_t n;
  if (!ask_u64("Sum of first N terms, N", 0, kMaxN, n)) return;
  auto t = Clock::now();
  Big s = prefix_sum(n, M, B, A);
  double ms = ms_since(t);
  show_big("  S(" + std::to_string(n) + ")", s, "sum_" + tag() + "_N" + std::to_string(n));
  std::cout << "  (closed form, " << std::fixed << std::setprecision(3) << ms << " ms)\n";
}

void do_index() {
  std::string s;
  if (!ask("Value to look up, digits only (Enter = back): ", s) || s.empty()) return;
  if (!all_digits(s) || s.size() > 1000000) { std::cout << "  Type a whole number (digits only).\n"; return; }
  auto t = Clock::now();
  auto k = inverse_index(big_from_string(s), M, B, A);
  double ms = ms_since(t);
  if (k) std::cout << "  It is term number k = " << *k << "   (" << std::fixed << std::setprecision(3) << ms << " ms)\n";
  else std::cout << "  Not a term of this sequence.   (" << std::fixed << std::setprecision(3) << ms << " ms)\n";
}

void do_verify() {
  uint64_t n;
  if (!ask_u64("Verify closed form for N (max 200000)", 0, 200000, n, true, 1000)) return;
  Big fast = prefix_sum(n, M, B, A), slow = sum_loop(n, M, B, A);
  std::cout << (fast == slow ? "  OK: closed form equals the term-by-term sum.\n"
                             : "  MISMATCH: please report this.\n");
  // spot-check the inverse on a few terms
  bool inv_ok = true;
  for (uint64_t k : {uint64_t(1), n ? n : 1, (n + 1) / 2 ? (n + 1) / 2 : 1}) {
    auto r = inverse_index(term(k, M, B, A), M, B, A);
    if (!r || *r > k) inv_ok = false;     // may be smaller only for repeated values
  }
  std::cout << (inv_ok ? "  OK: index lookup finds those terms.\n" : "  MISMATCH in index lookup.\n");
}

void do_bench() {
  uint64_t n;
  if (!ask_u64("Benchmark with N terms", 1, kMaxN, n, true, 100000)) return;
  double best = 1e18;
  Big fast;
  for (int i = 0; i < 5; ++i) {
    auto t = Clock::now();
    fast = prefix_sum(n, M, B, A);
    best = std::min(best, ms_since(t));
  }
  std::cout << std::fixed << std::setprecision(3) << "  closed form:  " << best << " ms (best of 5)\n";
  if (n <= 200000) {
    auto t = Clock::now();
    Big slow = sum_loop(n, M, B, A);
    double lm = ms_since(t);
    std::cout << "  term-by-term: " << lm << " ms\n"
              << "  speedup:      " << std::setprecision(0) << lm / best << "x\n"
              << "  results equal: " << (fast == slow ? "yes" : "NO") << "\n";
  } else {
    std::cout << "  (term-by-term skipped: N above 200000 would take too long)\n";
  }
  std::cout << "  checksum (sum mod " << CHECK_PRIME << "): " << big_mod_small(fast, CHECK_PRIME) << "\n";
}

// ----------------------------------------------------------------- geometry view
std::vector<std::pair<uint64_t, uint64_t>> factorize(uint64_t n) {
  std::vector<std::pair<uint64_t, uint64_t>> f;
  for (uint64_t p = 2; p * p <= n; ++p) {
    uint64_t e = 0;
    while (n % p == 0) { n /= p; ++e; }
    if (e) f.push_back({p, e});
  }
  if (n > 1) f.push_back({n, 1});
  return f;
}

// Smallest a, b >= 1 with B^a == A^b (B and A are powers of one number), else false.
bool power_relation(uint64_t b_, uint64_t a_, uint64_t& ea, uint64_t& eb) {
  auto fb = factorize(b_), fa = factorize(a_);
  if (fb.size() != fa.size()) return false;
  uint64_t u = 0, v = 0;
  for (size_t i = 0; i < fb.size(); ++i) {
    if (fb[i].first != fa[i].first) return false;
    uint64_t g = std::gcd(fb[i].second, fa[i].second);
    uint64_t x = fb[i].second / g, y = fa[i].second / g;
    if (i == 0) { u = x; v = y; }
    else if (x != u || y != v) return false;
  }
  ea = v;
  eb = u;
  return true;
}

// Rows rise steadily exactly when B > A^(M-1).
bool rows_rise() {
  uint64_t p = 1;
  for (uint64_t i = 0; i + 1 < M; ++i) {
    p *= A;
    if (p >= (uint64_t(1) << 32)) return false;   // A^(M-1) already exceeds any B
  }
  return B > p;
}

void do_geometry() {
  uint64_t rows;
  if (!ask_u64("Rows to show (1-8)", 1, 8, rows, true, 4)) return;
  const uint64_t cols = std::min<uint64_t>(M, 12);
  const size_t cells = static_cast<size_t>(rows * cols);
  std::vector<std::string> val(cells);
  std::map<std::string, std::vector<size_t>> groups;
  for (uint64_t e1 = 1; e1 <= rows; ++e1)
    for (uint64_t e2 = 1; e2 <= cols; ++e2) {
      size_t idx = static_cast<size_t>((e1 - 1) * cols + (e2 - 1));
      val[idx] = big_to_string(term((e1 - 1) * M + e2, M, B, A));
      groups[val[idx]].push_back(idx);
    }
  const std::string sym = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
  std::vector<char> mark(cells, '.');
  std::map<std::string, char> letter;
  std::vector<std::string> order;
  size_t repeated_cells = 0;
  for (size_t i = 0; i < cells; ++i) {
    const auto& g = groups[val[i]];
    if (g.size() < 2) continue;
    if (!letter.count(val[i])) {
      letter[val[i]] = order.size() < sym.size() ? sym[order.size()] : '*';
      order.push_back(val[i]);
    }
    mark[i] = letter[val[i]];
    ++repeated_cells;
  }

  std::cout << "\n  Grid: row e1 = turn, column e2 = place in turn\n"
               "  Same letter = same value.  '.' = value seen once.\n\n      ";
  for (uint64_t e2 = 1; e2 <= cols; ++e2) std::cout << std::setw(3) << e2;
  std::cout << "\n";
  for (uint64_t e1 = 1; e1 <= rows; ++e1) {
    std::cout << " e1=" << std::left << std::setw(2) << e1 << std::right;
    for (uint64_t e2 = 1; e2 <= cols; ++e2)
      std::cout << "  " << mark[static_cast<size_t>((e1 - 1) * cols + (e2 - 1))];
    std::cout << "\n";
  }
  if (cols < M) std::cout << "  (first " << cols << " of " << M << " columns shown)\n";

  std::cout << "\n  " << cells << " cells, " << groups.size() << " different values";
  if (repeated_cells) std::cout << ", " << repeated_cells << " cells share a value";
  std::cout << "\n";
  size_t shown = 0;
  for (const auto& v : order) {
    if (shown++ == 6) { std::cout << "  ... and " << order.size() - 6 << " more repeated values\n"; break; }
    std::cout << "  " << letter[v] << " = " << abbreviate(v) << "  at k=";
    const auto& g = groups[v];
    for (size_t i = 0; i < g.size() && i < 6; ++i) {
      uint64_t k = (g[i] / cols) * M + (g[i] % cols) + 1;
      std::cout << (i ? ", " : "") << k;
    }
    if (g.size() > 6) std::cout << ", ...";
    std::cout << "\n";
  }

  std::cout << std::fixed << std::setprecision(4)
            << "\n  log10(value) = e1 x " << std::log10(static_cast<double>(B))
            << " + e2 x " << std::log10(static_cast<double>(A)) << "\n";
  uint64_t ea = 0, eb = 0;
  bool dep = power_relation(B, A, ea, eb);
  if (!dep) {
    std::cout << "  Repeats: never. B and A are not powers of\n"
                 "  one number, so every term is different.\n";
  } else if (eb + 1 <= M) {
    std::cout << "  Repeats: YES. " << B << "^" << ea << " = " << A << "^" << eb << " and M > " << eb << ",\n"
                 "  so some values appear more than once.\n";
  } else {
    std::cout << "  Repeats: no for this M, although " << B << "^" << ea << " = " << A << "^" << eb << ".\n"
                 "  They start at M = " << eb + 1 << ".\n";
  }
  std::cout << "  Rises steadily: " << (rows_rise() ? "yes" : "no")
            << (rows_rise() ? "" : "  (needs B > A^(M-1))") << "\n";
}

void do_primes() {
  std::cout << "\n Primes:\n  1  Is a number prime?\n  2  Primes near the k-th term\n  3  Next and previous prime around the k-th term\n";
  uint64_t c;
  if (!ask_u64("Choose", 1, 3, c)) return;
  std::cout << std::fixed << std::setprecision(3);
  if (c == 1) {
    std::string s;
    if (!ask("Number to test, digits only (Enter = back): ", s) || s.empty()) return;
    if (!all_digits(s)) { std::cout << "  Type a whole number (digits only).\n"; return; }
    Big n = big_from_string(s);
    std::string label = big_to_string(n);
    if (label.size() > kMaxPrimeDigits) {
      std::cout << "  Prime tests here are limited to " << kMaxPrimeDigits << " digits.\n";
      return;
    }
    auto t = Clock::now();
    PrimeInfo info = classify(n);
    double ms = ms_since(t);
    label = abbreviate(label);
    std::string msg;
    if (info.kind == KIND_SMALL) msg = label + " is not prime (primes start at 2).";
    else if (info.kind == KIND_PRIME) msg = label + " is prime.";
    else if (info.kind == KIND_PROBABLE) msg = label + " is probably prime (passed 13 Miller-Rabin tests).";
    else if (info.factor) msg = label + " is composite (divisible by " + std::to_string(info.factor) + ").";
    else msg = label + " is composite (failed a Miller-Rabin test).";
    std::cout << "  " << msg << "   (" << ms << " ms)\n";
    return;
  }
  uint64_t k;
  if (!ask_u64("Term number k", 1, kMaxN, k)) return;
  uint64_t radius = 0;
  if (c == 2 && !ask_u64("Search radius", 1, 10000, radius, true, 100)) return;
  const std::string too_big = "  a_k has more than " + std::to_string(kMaxPrimeDigits) + " digits; prime search is limited to " +
                              std::to_string(kMaxPrimeDigits) + " digits.\n";
  uint64_t q = (k - 1) / M, r = (k - 1) % M;
  if (static_cast<double>(q + 1) * std::log10(static_cast<double>(B)) + static_cast<double>(r + 1) * std::log10(static_cast<double>(A)) >
      static_cast<double>(kMaxPrimeDigits + 2)) {
    std::cout << too_big;     // estimated from the logs, so a huge a_k is never built
    return;
  }
  Big a = term(k, M, B, A);
  std::string as = big_to_string(a);
  if (as.size() > kMaxPrimeDigits) { std::cout << too_big; return; }
  auto t = Clock::now();
  if (c == 2) {
    NearScan sc = scan_near(a, radius);
    double ms = ms_since(t);
    std::cout << "  a_k = " << abbreviate(as) << "   (never prime: a multiple of " << B << " and " << A << ")\n"
              << "  Primes within " << radius << " of a_k:\n";
    for (size_t i = 0; i < sc.found.size() && i < kMaxShownPrimes; ++i) {
      int64_t d = sc.found[i].first;
      std::cout << "    a_k" << (d > 0 ? '+' : '-') << (d > 0 ? d : -d) << " = " << abbreviate(big_to_string(sc.found[i].second)) << "\n";
    }
    if (sc.found.size() > kMaxShownPrimes) std::cout << "    ... and " << sc.found.size() - kMaxShownPrimes << " more\n";
    if (sc.found.empty()) std::cout << "    none\n";
    std::cout << "  " << sc.found.size() << " found; " << sc.tested << " candidates needed a full test.   (" << ms << " ms)\n";
  } else {
    auto nxt = next_prime(a);
    auto prv = prev_prime(a);
    double ms = ms_since(t);
    std::cout << "  a_k = " << abbreviate(as) << "\n  Next prime:     ";
    if (nxt) std::cout << "a_k+" << nxt->first << " = " << abbreviate(big_to_string(nxt->second)) << "\n";
    else std::cout << "none within " << SEARCH_LIMIT << "\n";
    std::cout << "  Previous prime: ";
    if (prv) std::cout << "a_k-" << prv->first << " = " << abbreviate(big_to_string(prv->second)) << "\n";
    else std::cout << "none within " << SEARCH_LIMIT << "\n";
    std::cout << "  (" << ms << " ms)\n";
  }
}

void do_params() {
  std::cout << "\n Presets:\n"
               "  1  M=37 B=3  A=7   (3^ceil(k/37) * 7^...)\n"
               "  2  M=3  B=45 A=5\n"
               "  3  M=3  B=2  A=5\n"
               "  4  custom\n";
  uint64_t c;
  if (!ask_u64("Choose", 1, 4, c)) return;
  if (c == 1) { M = 37; B = 3; A = 7; }
  else if (c == 2) { M = 3; B = 45; A = 5; }
  else if (c == 3) { M = 3; B = 2; A = 5; }
  else {
    uint64_t m, b, a;
    if (!ask_u64("M (terms per row)", 1, 1000000000, m, true, M)) return;
    if (!ask_u64("B (row base, 2..4294967295)", 2, 4294967295ull, b, true, B)) return;
    if (!ask_u64("A (column base, 2..4294967295)", 2, 4294967295ull, a, true, A)) return;
    M = m; B = b; A = a;
  }
  std::cout << "  Now using M=" << M << " B=" << B << " A=" << A << "\n";
}

void print_menu() {
  std::cout << "\n==============================\n"
               " EXPONENTIAL SEQUENCE ENGINE\n"
            << " M=" << M << "  B=" << B << "  A=" << A << "\n"
            << " a_k = " << B << "^ceil(k/" << M << ") * " << A << "^(((k-1) mod " << M << ")+1)\n"
               "==============================\n"
               " 1  Show table of terms\n"
               " 2  One term a_k\n"
               " 3  Sum of first N terms\n"
               " 4  Find the index of a value\n"
               " 5  Verify (closed form vs loop)\n"
               " 6  Benchmark\n"
               " 7  Change parameters\n"
               " 8  Show geometry (grid, repeats)\n"
               " 9  Primes (test, near a term, next)\n"
               " 0  Exit\n";
}

}  // namespace

int main(int argc, char** argv) {
  if (argc > 1) {
    std::string a = argv[1];
    if (a == "--version" || a == "-v") { std::cout << "Exponential-sequence " EXPSEQ_VERSION "\n"; return 0; }
    std::cout << "Exponential-sequence " EXPSEQ_VERSION " - interactive number machine\n"
                 "Run `numbers` with no arguments to open the menu.\n"
                 "For one-line answers use `expseq` (try: expseq sum 5).\n";
    return (a == "--help" || a == "-h") ? 0 : 2;
  }
  for (;;) {
    print_menu();
    std::string choice;
    if (!ask("Choose: ", choice)) break;
    try {
      if (choice == "1") do_table();
      else if (choice == "2") do_term();
      else if (choice == "3") do_sum();
      else if (choice == "4") do_index();
      else if (choice == "5") do_verify();
      else if (choice == "6") do_bench();
      else if (choice == "7") do_params();
      else if (choice == "8") do_geometry();
      else if (choice == "9") do_primes();
      else if (choice == "0" || choice == "q" || choice == "Q") break;
      else if (!choice.empty()) std::cout << "  Please choose 0-9.\n";
    } catch (const std::exception& e) {
      std::cout << "  Error: " << e.what() << "\n";
    }
    if (g_eof) break;
  }
  std::cout << "Bye.\n";
  return 0;
}
