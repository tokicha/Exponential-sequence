'use strict';
// Prime tools for sequence terms (JavaScript, native BigInt). Mirrors python/src/exponential_sequence/primes.py.
//
// Every term a_k = B^e1 * A^e2 (e1, e2 >= 1) is a multiple of B*A, so it is never prime. For a term `a` and a small
// prime p dividing it, a+d is divisible by p exactly when p divides d, so offsets are sieved by small primes before the
// expensive Miller-Rabin test.
//
// Miller-Rabin with the 13 prime bases 2..41 is deterministic (a proof) for n < 3,317,044,064,679,887,385,961,981
// (about 3.3e24). Above that the answer is "probably prime".

const SMALL = [2n, 3n, 5n, 7n, 11n, 13n, 17n, 19n, 23n, 29n, 31n, 37n, 41n, 43n, 47n];
const SMALL_SET = new Set(SMALL);
const MR_BASES = [2n, 3n, 5n, 7n, 11n, 13n, 17n, 19n, 23n, 29n, 31n, 37n, 41n];
const DETERMINISTIC_BELOW = 3317044064679887385961981n;
const SEARCH_LIMIT = 100000;   // how far nextPrime / prevPrime look

function toBigInt(x, name) {
  if (typeof x === 'bigint') return x;
  if (typeof x === 'number') {
    if (!Number.isInteger(x)) throw new TypeError(`${name} must be an integer`);
    if (!Number.isSafeInteger(x)) throw new RangeError(`${name} exceeds 2^53; pass a BigInt or string`);
    return BigInt(x);
  }
  if (typeof x === 'string' && /^-?\d+$/.test(x)) return BigInt(x);
  throw new TypeError(`${name} must be an integer, BigInt or decimal string`);
}

function toCount(x, name) {   // radius / limit: a non-negative safe integer
  const v = Number(toBigInt(x, name));
  if (v < 0) throw new RangeError(`${name} must be >= 0`);
  if (!Number.isSafeInteger(v)) throw new RangeError(`${name} is too large`);
  return v;
}

function modPow(base, exp, mod) {
  let r = 1n;
  base %= mod;
  while (exp > 0n) {
    if (exp & 1n) r = (r * base) % mod;
    base = (base * base) % mod;
    exp >>= 1n;
  }
  return r;
}

/** Miller-Rabin for odd n > 47 with no factor in SMALL. */
function millerRabin(n) {
  let d = n - 1n, s = 0;
  while ((d & 1n) === 0n) { d >>= 1n; s++; }
  for (const a of MR_BASES) {
    let x = modPow(a, d, n);
    if (x === 1n || x === n - 1n) continue;
    let composite = true;
    for (let r = 1; r < s; r++) {
      x = (x * x) % n;
      if (x === n - 1n) { composite = false; break; }
    }
    if (composite) return false;
  }
  return true;
}

/** { kind: 'small' | 'prime' | 'probable' | 'composite', factor: smallest small prime factor or null } */
function classify(n) {
  n = toBigInt(n, 'n');
  if (n < 2n) return { kind: 'small', factor: null };
  for (const p of SMALL) {
    if (n % p === 0n) return n === p ? { kind: 'prime', factor: null } : { kind: 'composite', factor: Number(p) };
  }
  if (!millerRabin(n)) return { kind: 'composite', factor: null };
  return { kind: n < DETERMINISTIC_BELOW ? 'prime' : 'probable', factor: null };
}

function isProbablePrime(n) {
  const k = classify(n).kind;
  return k === 'prime' || k === 'probable';
}

const residues = (a) => SMALL.map((p) => ((a % p) + p) % p);

/** Is x = a + d prime? res[i] = a mod SMALL[i]; counter.tested counts full Miller-Rabin runs. */
function cand(x, res, d, counter) {
  if (x < 2n) return false;
  if (SMALL_SET.has(x)) return true;
  const dd = BigInt(d);
  for (let i = 0; i < SMALL.length; i++) {
    if ((((res[i] + dd) % SMALL[i]) + SMALL[i]) % SMALL[i] === 0n) return false;
  }
  counter.tested++;
  return millerRabin(x);
}

/** { found: [{ offset, prime }, ...], tested } for every prime within `radius` of a (offset 0 skipped). */
function scanNear(a, radius) {
  a = toBigInt(a, 'a');
  radius = toCount(radius, 'radius');
  const res = residues(a), counter = { tested: 0 }, found = [];
  for (let d = -radius; d <= radius; d++) {
    const x = a + BigInt(d);
    if (d === 0 || x < 2n) continue;
    if (cand(x, res, d, counter)) found.push({ offset: d, prime: x });
  }
  return { found, tested: counter.tested };
}

/** { offset, prime } for the first prime above a (offset > 0), or null within `limit`. */
function nextPrime(a, limit = SEARCH_LIMIT) {
  a = toBigInt(a, 'a');
  limit = toCount(limit, 'limit');
  const res = residues(a), counter = { tested: 0 };
  for (let d = 1; d <= limit; d++) {
    const x = a + BigInt(d);
    if (cand(x, res, d, counter)) return { offset: d, prime: x };
  }
  return null;
}

/** { offset, prime } for the last prime below a (offset > 0), or null. */
function prevPrime(a, limit = SEARCH_LIMIT) {
  a = toBigInt(a, 'a');
  limit = toCount(limit, 'limit');
  const res = residues(a), counter = { tested: 0 };
  const room = a - 2n;                               // a - d >= 2
  const maxd = room < 0n ? 0 : (room < BigInt(limit) ? Number(room) : limit);
  for (let d = 1; d <= maxd; d++) {
    const x = a - BigInt(d);
    if (cand(x, res, -d, counter)) return { offset: d, prime: x };
  }
  return null;
}

/** All (probable) primes p with |p - a| <= radius, ascending, p != a. sieve=false tests every offset (slow oracle). */
function primesNear(a, radius, sieve = true) {
  a = toBigInt(a, 'a');
  radius = toCount(radius, 'radius');
  if (sieve) return scanNear(a, radius).found.map((f) => f.prime);
  const out = [];
  for (let d = -radius; d <= radius; d++) {
    const x = a + BigInt(d);
    if (x >= 2n && d !== 0 && isProbablePrime(x)) out.push(x);
  }
  return out;
}

module.exports = { classify, isProbablePrime, nextPrime, prevPrime, scanNear, primesNear, DETERMINISTIC_BELOW, SEARCH_LIMIT };
