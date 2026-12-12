'use strict';
// Tests the logic inside web/geometry.html (the part between the CORE markers) against the
// reference BigInt implementation, and checks the page stays self-contained.
const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');
const { term } = require('../src/index.js');

const html = fs.readFileSync(path.join(__dirname, '..', '..', 'web', 'geometry.html'), 'utf8');
const core = html.match(/\/\/ ==CORE==([\s\S]*?)\/\/ ==END CORE==/)[1];
const api = new Function(core + ';return {relation,rises,buildTerms,exactValue,abbreviate};')();

test('geometry page: distinct values, repeats and ordering match brute force', () => {
  const bases = [2, 3, 4, 5, 6, 7, 8, 9, 10, 27, 36, 45, 4294967295];
  let n = 0;
  for (const B of bases) for (const A of bases) for (const M of [1, 2, 3, 4, 7]) {
    const N = 40, d = api.buildTerms(N, M, B, A);
    const seen = new Map();
    for (let k = 1; k <= N; k++) { const v = term(k, M, B, A); seen.set(v, (seen.get(v) || 0) + 1); }
    assert.strictEqual(d.distinct, seen.size, `distinct ${M} ${B} ${A}`);
    assert.strictEqual(d.dupGroups, [...seen.values()].filter((c) => c > 1).length, `dups ${M} ${B} ${A}`);
    const last = d.terms[N - 1];
    assert.strictEqual(api.exactValue(last.e1, last.e2, B, A), term(N, M, B, A));
    const seq = []; for (let k = 1; k <= 60; k++) seq.push(term(k, M, B, A));
    assert.strictEqual(api.rises(M, B, A), seq.every((v, i) => i === 0 || seq[i - 1] < v), `rises ${M} ${B} ${A}`);
    n++;
  }
  assert.ok(n > 600);
});

test('geometry page: power relation', () => {
  assert.deepStrictEqual(api.relation(4, 2), { a: 1, b: 2 });
  assert.deepStrictEqual(api.relation(3, 3), { a: 1, b: 1 });
  assert.strictEqual(api.relation(3, 7), null);
  assert.strictEqual(api.relation(4, 6), null);
});

test('geometry page is self-contained (works offline)', () => {
  assert.ok(!/(src|href)\s*=\s*["']https?:/i.test(html), 'no external resources');
  assert.ok(!/<script[^>]+src=/i.test(html), 'no external scripts');
});

test('three.js page shares the tested core and pins its library', () => {
  const h3 = fs.readFileSync(path.join(__dirname, '..', '..', 'web', 'geometry3d.html'), 'utf8');
  const core3 = h3.match(/\/\/ ==CORE==([\s\S]*?)\/\/ ==END CORE==/)[1];
  assert.strictEqual(core3, core, 'both pages must use the identical, tested core');
  const urls = [...h3.matchAll(/https?:\/\/[^\s'"<>)]+/g)].map((m) => m[0]);
  assert.deepStrictEqual([...new Set(urls)], ['https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js']);
  assert.ok(!/<script[^>]+src=/i.test(h3), 'three.js is loaded by the guarded loader, not a fixed script tag');
});
