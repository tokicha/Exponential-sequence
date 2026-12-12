#!/usr/bin/env node
'use strict';
const { term, prefixSum, inverseIndex, sequence } = require('../src/index.js');

function main(argv) {
  let M = 3n, B = 45n, A = 5n;
  const pos = [];
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if ((a === '-M' || a === '-B' || a === '-A') && i + 1 < argv.length) {
      const raw = argv[++i];
      if (!/^\d+$/.test(raw)) { console.error(`error: ${a} expects a non-negative integer, got '${raw}'`); return 2; }
      const v = BigInt(raw);
      if (a === '-M') M = v; else if (a === '-B') B = v; else A = v;
    } else pos.push(a);
  }
  if (pos.length !== 2) {
    console.error('usage: expseq [-M m] [-B b] [-A a] term K | sum N | index VALUE | seq N');
    return 2;
  }
  const [cmd, arg] = pos;
  try {
    if (cmd === 'term') console.log(term(arg, M, B, A).toString());
    else if (cmd === 'sum') console.log(prefixSum(arg, M, B, A).toString());
    else if (cmd === 'index') { const k = inverseIndex(arg, M, B, A); console.log(k === null ? 'none' : k.toString()); }
    else if (cmd === 'seq') for (const v of sequence(arg, M, B, A)) console.log(v.toString());
    else { console.error(`unknown command: ${cmd}`); return 2; }
  } catch (e) {
    console.error(`error: ${e.message}`);
    return 2;
  }
  return 0;
}
process.exitCode = main(process.argv.slice(2));
