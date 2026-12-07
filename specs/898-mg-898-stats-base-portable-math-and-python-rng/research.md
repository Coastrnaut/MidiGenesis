# Research: MG-898 statistics base

## D1. Which functions does CPython 3.12 call for math.exp, erfc, lgamma on Windows?

- Decision: exp, erfc, log, log1p, pow, sin, cos, tanh, atanh, sqrt call the C runtime (ucrtbase); lgamma is
  CPython's own Lanczos routine (`m_lgamma` with `lanczos_sum`, g = 6.024680040776729583740234375, reflection through
  `m_sinpi`). The base calls the same C runtime functions and ports `m_lgamma`.
- Evidence (2026-12-07, 3,000 arguments in [-50, 300]): C++ built with the dynamic runtime (/MD, the project default)
  matched Python bit for bit on exp, erfc, lgamma (port) and log1p (0 differences). With the static runtime (/MT) erfc
  differed on 115 of 3,000 (1 ulp); a port of CPython's old `m_erfc` series/continued fraction differed on 913, so
  3.12 does not use it.
- Alternatives: correctly rounded double-double implementations (rejected: the C runtime exp is not correctly rounded,
  82 of 20,000 values differ from the correctly rounded result, so they could not equal Python bit for bit);
  fdlibm ports (same objection).
- Consequence: bit equality holds on the primary platform; on Linux the same calls reach glibc and differences are
  reported under the Track B log/exp tolerance (reproduction-rules.md section 2), never as bit equality.

## D2. CPython 3.12 `sum()` over floats

- Decision: Neumaier compensated summation as CPython 3.12 `builtin_sum_impl`: integers accumulate exactly; the first
  float is added to the integer total (`0 + x`); then `t = f + x; c += (|f| >= |x|) ? (f - t) + x : (x - t) + f;
  f = t`; an integer item in the float path is added without compensation; at the end `if (c && isfinite(c)) f += c`.
  An empty sum is the integer 0.
- Verified by pins over vectors with cancellation (1e16, 1, -1e16), negative zero, an infinity and mixed ints.
- `stats.mean` loops by hand left to right (no compensation): kept as a separate plain sum.

## D3. Python repr and format "g"

- Decision: digits from `std::to_chars(double)` in scientific shortest form (round-trip shortest, nearest on ties, as
  Python's `_Py_dg_dtoa` mode 0); repr uses fixed notation when the decimal exponent e (value = d.ddd x 10^e) satisfies
  -4 <= e < 16, else `d.ddde+XX` with at least two exponent digits; fixed integral values get ".0"; nan, inf, -inf.
  `format(x, "g")` is `std::to_chars(x, general, 6)` adjusted to Python's rules (exponent at least two digits, no
  trailing zeros, fixed when -4 <= e < 6).

## D4. random.Random port

- Decision: MT19937 (`init_genrand(19650218)` then `init_by_array` with the absolute seed as little-endian 32-bit words,
  at least one word); `random() = (a*67108864 + b) / 2^53` with a = u32 >> 5, b = u32 >> 6; `getrandbits(k)` (k <= 32:
  u32 >> (32 - k); larger k: words least significant first, the last word shifted); `_randbelow(n)`: k = bit_length(n),
  draw `getrandbits(k)` until < n; `randrange(a, b)` = a + _randbelow(b - a); `gauss` with the cached `gauss_next`
  (x2pi = random() * 2 pi; g2rad = sqrt(-2 log(1 - random()))); `sample(population, k)` with CPython 3.12's set-size
  rule (setsize 21, plus 4 ** ceil(log(3k, 4)) when k > 5; pool swap or rejection set).

## D5. Draw order

- Decision: `_draw(rng, items)` = n draws of `rng.range(0, n - 1)` (RandomStream.below(n) with the 2^64 threshold
  rejection), none for n = 1; cluster resample = draw cluster indices, then for each drawn cluster in order draw its
  units. Permutation flips: one `random() < 0.5` per non-zero difference per arrangement. Pins record the first 1,000
  indices (or flip bits) on the MG-721 fixtures percentile_bootstrap_ci.json and cluster_bootstrap_ci.json, seed
  20261203, and on 20 synthetic non-zero differences.

## D6. Option names and the studio's global options

- Decision: `studio stats describe` takes no option; later commands read data with `--data FILE` because `--input` is
  the studio's song option (a different meaning); the seed is the studio's global `--seed`.
