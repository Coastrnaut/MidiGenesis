# Research: MG-929

## R1 Level results source
- Decision: `--recorded LIST` reads recorded `validity levels` results (envelope or bare result); `levels:DIR` plants in
  process with `plantConstruct` (hashes only, no metric values) for every `.mgl` of DIR, song id = file stem, seeds
  20261203..20261205, every construct.
- Rationale: the level manifest needs only label hashes; running metric reports for 3,888 pieces is unnecessary. The
  in-process path equals the MG-717 builder (same order: levels, then seeds), so it reproduces the v1 manifest.
- Alternatives: run `validity levels` in process per song and seed (slow, same hashes).

## R2 Python numerics
- Decision: `sum` over floats uses CPython 3.12's Neumaier compensation (compensation added at the end when non-zero
  and finite); `stats.mean` is a plain left-to-right loop; `x ** 2` is `x * x`.
- Rationale: bit-identical results with E43 on the same input.

## R3 Python random
- Decision: MT19937 with `init_by_array`; int seeds use the 32-bit words of |n|; str seeds use version 2
  (`int.from_bytes(s + sha512(s), "big")`); `random()` = (a>>5 * 2^26 + b>>6) / 2^53; `getrandbits(k <= 32)` = word >>
  (32 - k); `_randbelow` by rejection; `shuffle` from the end; `randrange(n)` = `_randbelow(n)`.
- Rationale: needed for `control.random`, the permutation flips above 16 values, E06 and E60.

## R4 Case-set comparison
- Decision: value comparison (Python `!=`); `expected_sha256`/`actual_sha256` are sha256 of the canonical dump
  (`json.dumps(indent=1, sort_keys=True)`) of the frozen value and of the regeneration; differing entries are named by
  case id (`changed`, `missing`, `extra`) and top-level fields by `field:<name>`.
- Rationale: CRLF checkouts of cases.json must not change the verdict; the Python compares values.

## R5 Construct map
- Decision: the E43 CONSTRUCT_MAP is built in (declaration order kept: it fixes the summation order of the song value).
- Alternatives: a `--construct-map` file (deferred: JSON objects lose order in the core Json type).
