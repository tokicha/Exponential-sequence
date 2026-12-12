'use strict';
const test = require('node:test');
const assert = require('node:assert');
const { term, classify, isProbablePrime, nextPrime, prevPrime, scanNear, primesNear, DETERMINISTIC_BELOW } = require('../src/index.js');

function sieve(n) {
  const sv = new Uint8Array(n + 1).fill(1);
  sv[0] = sv[1] = 0;
  for (let i = 2; i * i <= n; i++) if (sv[i]) for (let j = i * i; j <= n; j += i) sv[j] = 0;
  return sv;
}

// Independent oracle: Miller-Rabin with the Jaeschke/Sinclair 7 bases, proven for all n < 2^64.
function modPow(b, e, m) { let r = 1n; b %= m; while (e > 0n) { if (e & 1n) r = r * b % m; b = b * b % m; e >>= 1n; } return r; }
function mr64(n) {
  if (n < 2n) return false;
  for (const p of [2n, 3n, 5n, 7n, 11n, 13n, 17n, 19n, 23n, 29n, 31n, 37n]) if (n % p === 0n) return n === p;
  let d = n - 1n, s = 0;
  while (d % 2n === 0n) { d /= 2n; s++; }
  outer: for (let a of [2n, 325n, 9375n, 28178n, 450775n, 9780504n, 1795265022n]) {
    a %= n;
    if (a === 0n) continue;
    let x = modPow(a, d, n);
    if (x === 1n || x === n - 1n) continue;
    for (let r = 1; r < s; r++) { x = x * x % n; if (x === n - 1n) continue outer; }
    return false;
  }
  return true;
}

test('classify matches a sieve for every n <= 200000', () => {
  const sv = sieve(200000);
  for (let n = 0; n <= 200000; n++) {
    const { kind, factor } = classify(n);
    assert.strictEqual(kind === 'prime' || kind === 'probable', sv[n] === 1, `n=${n}`);
    if (kind === 'composite' && factor !== null) assert.ok(n % factor === 0 && n !== factor, `n=${n}`);
  }
});

test('classify matches an independent 64-bit test on random odd numbers', () => {
  let seed = 99n;
  const rnd = () => { seed = (seed * 6364136223846793005n + 1442695040888963407n) & ((1n << 64n) - 1n); return seed; };
  for (const bits of [20n, 31n, 32n, 33n, 48n, 63n, 64n])
    for (let i = 0; i < 300; i++) {
      const n = (rnd() >> (64n - bits)) | 1n;
      assert.strictEqual(isProbablePrime(n), mr64(n), `n=${n}`);
    }
});

test('known primes, strong pseudoprimes and the proof limit', () => {
  for (const n of [2n ** 61n - 1n, 2n ** 64n - 59n]) assert.strictEqual(classify(n).kind, 'prime');
  for (const n of [2n ** 89n - 1n, 2n ** 107n - 1n, 2n ** 127n - 1n, 2n ** 521n - 1n]) assert.strictEqual(classify(n).kind, 'probable');
  for (const n of [2n ** 67n - 1n, 561n, 3215031751n, 3825123056546413051n, 318665857834031151167461n])
    assert.strictEqual(classify(n).kind, 'composite', String(n));
  assert.strictEqual(DETERMINISTIC_BELOW, 3317044064679887385961981n);
  assert.strictEqual(classify(DETERMINISTIC_BELOW).kind, 'probable');
});

test('scanNear / nextPrime / prevPrime are exactly the primes (vs sieve)', () => {
  const sv = sieve(100000);
  for (const a of [4, 10, 21, 63, 225, 1029, 9261, 11907, 50625]) {
    const { found, tested } = scanNear(a, 150);
    const expect = [];
    for (let d = -150; d <= 150; d++) if (d && a + d >= 2 && sv[a + d]) expect.push({ offset: d, prime: BigInt(a + d) });
    assert.deepStrictEqual(found, expect, `a=${a}`);
    assert.ok(tested <= expect.length + 301);
    const nx = nextPrime(a), pv = prevPrime(a);
    assert.ok(sv[Number(nx.prime)] && nx.prime > BigInt(a), `next ${a}`);
    for (let x = a + 1; x < Number(nx.prime); x++) assert.ok(!sv[x], `gap after ${a}`);
    assert.ok(sv[Number(pv.prime)] && pv.prime < BigInt(a), `prev ${a}`);
    for (let x = Number(pv.prime) + 1; x < a; x++) assert.ok(!sv[x], `gap before ${a}`);
  }
});

test('values below 2 terminate (nextPrime(0) once looped forever in the other languages)', () => {
  assert.deepStrictEqual(nextPrime(0), { offset: 2, prime: 2n });
  assert.deepStrictEqual(nextPrime(1), { offset: 1, prime: 2n });
  assert.deepStrictEqual(nextPrime(-5), { offset: 7, prime: 2n });
  assert.strictEqual(prevPrime(2), null);
  assert.deepStrictEqual(scanNear(3, 5).found.map((f) => [f.offset, Number(f.prime)]), [[-1, 2], [2, 5], [4, 7]]);
});

test('sieved primesNear equals the unsieved oracle, and terms are never prime', () => {
  for (const [B, A, M, k] of [[3, 7, 3, 1], [3, 7, 3, 9], [3, 7, 3, 60], [45, 5, 3, 25], [2, 5, 4, 30], [4, 2, 3, 20], [10, 10, 2, 15]]) {
    const a = term(k, M, B, A);
    const ps = primesNear(a, 300);
    assert.deepStrictEqual(ps, primesNear(a, 300, false), `${B} ${A} ${M} ${k}`);
    assert.ok(!ps.includes(a));
  }
});

test('input validation', () => {
  assert.throws(() => classify(1.5), TypeError);
  assert.throws(() => classify({}), TypeError);
  assert.throws(() => primesNear(10, -1), RangeError);
  assert.strictEqual(classify('97').kind, 'prime');
  assert.strictEqual(classify(97n).kind, 'prime');
});
