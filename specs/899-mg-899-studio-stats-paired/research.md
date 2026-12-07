# Research: `studio stats paired` (MG-899)

## D1. Operation order is the port's contract

- Decision: each function follows stats.py statement by statement: CPython `sum()` (MG-898 pySum) wherever stats.py
  calls `sum` over floats, integer sums where it sums integers (Pratt ranks), plain loops where it loops, Python
  `min(a, b)` as "b if b < a else a", stable sorts (Python sort is stable; -0.0 and 0.0 keep their order), round half
  to even for `round`.
- Rationale: bit equality with the oracle (FR-006); tolerance-only parity would hide drift.
- Alternatives: a cleaner numeric implementation (rejected: different bits).

## D2. One bootstrap engine

- Decision: `_boot_values` with the MG-898 draw routines (RandomStream, `_draw` rule, two-stage cluster draw) and the
  percentile and cluster interval rows are ported here, because Hodges-Lehmann needs them; MG-902 adds BCa and the
  command over the same engine.
- Alternatives: port them in MG-902 and duplicate here (rejected).

## D3. stats.py defects are reported, not fixed

- Decision: stats.py raises TypeError for a Pratt Wilcoxon above EXACT_LIMIT (tie_correction None used before the
  Pratt branch). The port raises the same error; the command exits 1 `studio.stats.oracle_error`. Reported to research.
- Alternatives: compute the Pratt normal approximation (rejected: no oracle to compare, invented value).

## D4. MDE cost

- Decision: `power_wilcoxon` draws `reps` x n gauss values per effect step; `_wilcoxon_critical(n, alpha)` is a pure
  function and is cached per thread for the process; results are unchanged.
- Rationale: SC-004; Python recomputes it each call.

## D5. Input and refusals

- Decision: diffs or clusters through `--params` or `--data FILE` (object; keys merged, a duplicate key exits 2); the
  closed params schema refuses unknown params; test, alternative and zero_method are enums; the margin must be a
  positive number. Python's `isinstance(x, (int, float))` keeps booleans; JSON booleans in diffs count as 1 and 0.
- Not estimable: an empty input gives reason "no units" (stats.py's bootstrap reason); all zeros give "no non-zero
  differences"; numbers stay the stats.py ones.

## D6. Parity comparison

- Decision: the governance test calls stats.py functions for every reference case of the five methods and for the
  synthetic cases, builds the expected result object with the same assembly rules as the contract, and compares it
  with the command's result field by field (floats by exact equality after JSON, NaN/inf as null, int vs float type
  checked). The C++ library is checked against the reference `expect` values by `core.r7_stats_paired`.
