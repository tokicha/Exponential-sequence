'use strict';
const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');
const { term, prefixSum, inverseIndex, inverseIndexReference, sumLoop } = require('../src/index.js');

test('paper example', () => {
  assert.deepStrictEqual([1, 2, 3, 4, 5].map((k) => term(k, 3)), [225n, 1125n, 5625n, 10125n, 50625n]);
  assert.strictEqual(prefixSum(5, 3), 67725n);
});

test('closed form equals brute force', () => {
  for (const [B, A] of [[45, 5], [2, 5], [4, 2], [7, 3], [3, 2], [2, 2]])
    for (let M = 1; M <= 6; M++)
      for (let N = 0; N < 60; N++) assert.strictEqual(prefixSum(N, M, B, A), sumLoop(N, M, B, A));
});

test('inverse index: members and non-members', () => {
  assert.strictEqual(inverseIndex(50625n, 3), 5n);
  for (const v of [0n, 1n, 5n, 45n, 224n, 226n]) assert.strictEqual(inverseIndex(v, 3), null);
});

test('validation', () => {
  assert.throws(() => term(0, 3), RangeError);
  assert.throws(() => term(1, 0), RangeError);
  assert.throws(() => term(1, 3, 1, 5), RangeError);
  assert.throws(() => term(1.5, 3), TypeError);
});

test('CLI reports bad input with a message and exit code 2 (no stack trace)', () => {
  const { spawnSync } = require('node:child_process');
  const cli = path.join(__dirname, '..', 'bin', 'expseq.js');
  for (const args of [['-M', 'abc', 'term', '5'], ['-M', '0', 'term', '1'], ['sum', 'abc'], ['term', '0']]) {
    const r = spawnSync(process.execPath, [cli, ...args], { encoding: 'utf8' });
    assert.strictEqual(r.status, 2, args.join(' '));
    assert.match(r.stderr, /^error: /, args.join(' '));
    assert.doesNotMatch(r.stderr, /\bat .*\.js:\d+/, 'no stack trace');
  }
  assert.strictEqual(spawnSync(process.execPath, [cli, 'sum', '5'], { encoding: 'utf8' }).stdout.trim(), '67725');
});

test('golden vectors', () => {
  const file = path.join(__dirname, '..', '..', 'vectors', 'golden.tsv');
  let n = 0;
  for (const line of fs.readFileSync(file, 'utf8').split('\n')) {
    if (!line.trim() || line.startsWith('#')) continue;
    const [op, M, B, A, arg, exp] = line.trim().split(/\s+/);
    let got;
    if (op === 'term') got = term(arg, M, B, A).toString();
    else if (op === 'sum') got = prefixSum(arg, M, B, A).toString();
    else { const k = inverseIndex(arg, M, B, A); got = k === null ? 'none' : k.toString(); }
    assert.strictEqual(got, exp, `${op} ${M} ${B} ${A} ${arg.slice(0, 30)}`);
    n++;
  }
  assert.ok(n > 300);
});

test('fast inverse matches reference (members, near-misses, random)', () => {
  let seed = 12345n;
  const rnd = (n) => { seed = (seed * 6364136223846793005n + 1442695040888963407n) & ((1n << 64n) - 1n); return Number((seed >> 33n) % BigInt(n)); };
  const sets = [[45, 5], [3, 7], [2, 5], [4, 2], [10, 10], [2, 2], [7, 3], [6, 4], [4294967295, 4294967291], [2, 4294967295]];
  for (const [B, A] of sets)
    for (const M of [1, 2, 3, 4, 7, 20, 150])
      for (let t = 0; t < 12; t++) {
        const v = term(1 + rnd(600), M, B, A);
        const bB = BigInt(B), bA = BigInt(A);
        const probes = [v, v + 1n, v - 1n, v * BigInt([2, 3, 5, 7][rnd(4)]), v / BigInt([2, 3][rnd(2)]),
                        v * bB, v * bA, bB ** BigInt(1 + rnd(80)), bA ** BigInt(1 + rnd(M + 2))];
        for (const x of probes)
          assert.strictEqual(inverseIndex(x, M, B, A), inverseIndexReference(x, M, B, A), `${B} ${A} ${M} ${x}`.slice(0, 80));
      }
});

test('fast inverse on a huge value', () => {
  assert.strictEqual(inverseIndex(term(2000000, 3, 3, 7), 3, 3, 7), 2000000n);
});
