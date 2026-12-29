# exponential-sequence (JavaScript)

Exact row-block exponential sequences `a_k = B^(q+1) * A^(r+1)`, `q, r = divmod(k-1, M)`, on native `BigInt`.
Same contract as the Python and C++ versions (`vectors/golden.tsv`).

```js
const { term, prefixSum, inverseIndex, nextPrime } = require('exponential-sequence');
term(5, 3);            // 50625n
prefixSum(5, 3);       // 67725n   (closed form, O(1) big-number operations)
inverseIndex(50625n, 3); // 5n     (null if the value is not a term)
nextPrime(term(1, 3));   // { offset: 2, prime: 227n }
```

Arguments may be numbers (safe integers), BigInts or decimal strings; results are BigInts. Invalid input throws
`RangeError` / `TypeError`. Prime tools: `classify`, `isProbablePrime`, `nextPrime`, `prevPrime`, `scanNear`, `primesNear` (Miller-Rabin, proven for n < 3.3e24, `'probable'` above).
CLI: `expseq -M 3 sum 5`.
Full docs: see the repository `docs/` folder.
