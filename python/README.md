# exponential-sequence (Python)

Exact row-block exponential sequences `a_k = B^(q+1) * A^(r+1)`, `q, r = divmod(k-1, M)`.

```python
from exponential_sequence import term, prefix_sum, inverse_index
term(5, 3)             # 50625
prefix_sum(5, 3)       # 67725  (closed form, O(1) big-number operations)
inverse_index(50625, 3)  # 5  (None if not a term)
```

Prime tools (`classify`, `next_prime`, `prev_prime`, `primes_near`, `scan_near`) are exported too. Non-integer arguments raise `TypeError`, out-of-range ones `ValueError`.

CLI: `expseq -M 3 sum 5`, `expseq index 50625`, `expseq seq 10`.
Python >= 3.11 limits int/str conversion to 4300 digits; the CLI lifts the limit,
library users can call `sys.set_int_max_str_digits(0)`.
Full docs: see the repository `docs/` folder.
