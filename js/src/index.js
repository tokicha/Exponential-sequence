'use strict';
// Exponential-sequence (JavaScript, native BigInt).
//   a_k = B^(q+1) * A^(r+1),  q, r = divmod(k-1, M),  k >= 1

const MAX_BASE = 1n << 32n;
const CHECK_PRIME = 4294967291n;

function toBig(x, name) {
  if (typeof x === 'bigint') return x;
  if (typeof x === 'number') {
    if (!Number.isInteger(x)) throw new TypeError(`${name} must be an integer`);
    if (!Number.isSafeInteger(x)) throw new RangeError(`${name} exceeds 2^53; pass a BigInt or string`);
    return BigInt(x);
  }
  if (typeof x === 'string' && /^-?\d+$/.test(x)) return BigInt(x);
  throw new TypeError(`${name} must be an integer, BigInt or decimal string`);
}

function params(M, B, A) {
  M = toBig(M, 'M'); B = toBig(B, 'B'); A = toBig(A, 'A');
  if (M < 1n) throw new RangeError('M must be >= 1');
  if (B < 2n || B >= MAX_BASE) throw new RangeError('B must satisfy 2 <= B < 2^32');
  if (A < 2n || A >= MAX_BASE) throw new RangeError('A must satisfy 2 <= A < 2^32');
  return [M, B, A];
}

/** x^1 + ... + x^n (0 for n = 0) */
function geo(x, n) {
  return (x ** (n + 1n) - x) / (x - 1n);
}

function term(k, M, B = 45n, A = 5n) {
  [M, B, A] = params(M, B, A);
  k = toBig(k, 'k');
  if (k < 1n) throw new RangeError('k must be >= 1');
  const q = (k - 1n) / M, r = (k - 1n) % M;
  return B ** (q + 1n) * A ** (r + 1n);
}

/** Closed form: O(1) big-number operations. */
function prefixSum(N, M, B = 45n, A = 5n) {
  [M, B, A] = params(M, B, A);
  N = toBig(N, 'N');
  if (N < 0n) throw new RangeError('N must be >= 0');
  const q = N / M, r = N % M;
  let total = geo(A, M) * geo(B, q);
  if (r) total += B ** (q + 1n) * geo(A, r);
  return total;
}

function* sequence(n, M, B = 45n, A = 5n) {
  [M, B, A] = params(M, B, A);
  n = toBig(n, 'n');
  let row = 1n, cur = 0n;
  for (let k = 0n; k < n; k++) {
    if (k % M === 0n) { row *= B; cur = row * A; } else { cur *= A; }
    yield cur;
  }
}

/** O(N) baseline / oracle. */
function sumLoop(N, M, B = 45n, A = 5n) {
  let t = 0n;
  for (const v of sequence(N, M, B, A)) t += v;
  return t;
}

/** Slow oracle: peel B off one factor at a time. Kept for tests/benchmarks. */
function inverseIndexReference(value, M, B = 45n, A = 5n) {
  [M, B, A] = params(M, B, A);
  let cur = toBig(value, 'value');
  if (cur < 1n) return null;
  let i = 0n;
  for (;;) {
    if (cur % B !== 0n) return null;
    cur /= B;
    i++;
    const k = matchRow(cur, i, M, A);
    if (k !== null) return k;
  }
}

/** If w === A^j with 1 <= j <= M return the index of B^i * A^j, else null. */
function matchRow(w, i, M, A) {
  let j = 0n;
  while (j <= M && w % A === 0n) { w /= A; j++; }
  return (w === 1n && j >= 1n && j <= M) ? (i - 1n) * M + j : null;
}

/** True iff every prime factor of B also divides A (then rows may repeat values). */
function sharesAllPrimes(b, a) {
  for (;;) {
    let x = b, y = a;
    while (y) [x, y] = [y, x % y];
    if (x === 1n) return b === 1n;
    b /= x;
  }
}

function bitLength(v) { return v.toString(2).length; }

/**
 * Smallest k with term(k) === value, or null.
 * Bit length pins the row to a small window; one big division by B^i_lo, then cheap
 * small divisions (instead of one big division per row).
 */
function inverseIndex(value, M, B = 45n, A = 5n) {
  [M, B, A] = params(M, B, A);
  value = toBig(value, 'value');
  if (value < 1n) return null;
  const lb = Math.log2(Number(B)), la = Math.log2(Number(A));
  let i = BigInt(Math.max(1, Math.floor((bitLength(value) - 1 - Number(M) * la) / lb) - 1));
  const p = B ** i;
  if (value % p !== 0n) return null;
  let w = value / p;
  if (!sharesAllPrimes(B, A)) {
    while (w % B === 0n) { w /= B; i++; }
    return matchRow(w, i, M, A);
  }
  for (;;) {
    const k = matchRow(w, i, M, A);
    if (k !== null) return k;
    if (w % B !== 0n) return null;
    w /= B; i++;
  }
}

module.exports = {
  term, prefixSum, inverseIndex, inverseIndexReference, sequence, sumLoop, geo, CHECK_PRIME,
  ...require('./primes'),   // classify, isProbablePrime, nextPrime, prevPrime, scanNear, primesNear
};
