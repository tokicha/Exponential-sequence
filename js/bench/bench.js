'use strict';
// Same flags/TSV format as the Python and C++ benchmarks.
const { term, prefixSum, inverseIndex, inverseIndexReference, sumLoop, CHECK_PRIME } = require('../src/index.js');

const opts = { n: '1000,10000,100000', m: '3', b: '45', a: '5', repeats: '5', 'loop-limit': '20000' };
for (let i = 2; i + 1 < process.argv.length; i += 2) opts[process.argv[i].replace(/^--/, '')] = process.argv[i + 1];
const M = BigInt(opts.m), B = BigInt(opts.b), A = BigInt(opts.a);
const repeats = parseInt(opts.repeats, 10), loopLimit = parseInt(opts['loop-limit'], 10);

function timeMs(fn, reps) {
  let res = fn();  // warmup
  const s = [];
  for (let i = 0; i < reps; i++) {
    const t0 = process.hrtime.bigint();
    res = fn();
    s.push(Number(process.hrtime.bigint() - t0) / 1e6);
  }
  s.sort((x, y) => x - y);
  return [s[0], s[Math.floor(s.length / 2)], res];
}
const row = (op, n, mn, md, chk) => console.log(['js', op, n, M, B, A, mn.toFixed(3), md.toFixed(3), chk].join('\t'));

for (const tok of opts.n.split(',')) {
  const n = BigInt(tok);
  let [mn, md, v] = timeMs(() => prefixSum(n, M, B, A), repeats);
  row('closed', tok, mn, md, v % CHECK_PRIME);
  if (Number(n) <= loopLimit) {
    let v2;
    [mn, md, v2] = timeMs(() => sumLoop(n, M, B, A), Math.max(1, repeats >> 1));
    if (v2 !== v) { console.error('closed form disagrees with loop'); process.exit(1); }
    row('loop', tok, mn, md, v2 % CHECK_PRIME);
  }
  const t = term(n, M, B, A);
  let k;
  [mn, md, k] = timeMs(() => inverseIndex(t, M, B, A), repeats);
  row('index', tok, mn, md, k);
  if (Number(n) <= loopLimit) {
    let k2;
    [mn, md, k2] = timeMs(() => inverseIndexReference(t, M, B, A), Math.max(1, repeats >> 1));
    if (k2 !== k) { console.error('fast inverse disagrees with reference'); process.exit(1); }
    row('index_ref', tok, mn, md, k2);
  }
}
