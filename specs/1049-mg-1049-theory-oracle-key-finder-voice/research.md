# Research: MG-1049 independent theory oracle, part a

## R1 Port source (plan Q1)

- Decision: port `theory_reference.py` (reference version 3) rule by rule; read the definitions (v1, v2, A1, A2), the
  fixture contract and the reference protocol beside it. Never open `src/theory/**`, `src/analysis/key_estimate.cpp`,
  `include/midigenesis/theory/**`, `include/midigenesis/analysis/key_estimate.h`, `src/cli/studio_theory.cpp`.
- Rationale: the plan allows it (R8F34 "may port independently authored theory_reference.py without reading
  src/theory"); the reference is clean-room under a recorded protocol, so the port inherits that status.
- Alternative: write from the definitions only (rejected: slower, and byte parity in MG-1050 needs the reference's
  conventions, e.g. sort orders and evidence fields, which the definitions do not fix completely).
- R2 case: "only one practical method" for each rule (the definitions fix the algorithm); independence comes from
  authorship and the separate executable, anchored by hand goldens (R3). Recorded per rule in PROTOCOL.md.

## R2 Tables (R5)

- Typed from the definitions: section 2 (vocabulary, dominant and tonic sets, bar/beat ticks, range profiles),
  12.1 (`kk`, `temperley`), 12.3 (tie tolerance 1e-9). Not copied from the Python file.
- Shared derivation: both product and oracle transcribe the same open-implementation values (1982/1999 tables not
  read). Mitigation: worked examples 12a-12d as goldens; research ruling requested in the R7 review.
- `as` profile: not ported (definitions GAP: unverified; no consumer: E51 uses the default `kk`, E52 calls
  `estimate_key(..., profile="kk")`); `--profile as` exits 2 with "profile as is retired (definitions 12.1: unverified;
  no consumer)".

## R3 Output format for byte parity (for MG-1050)

- Python `json.dumps(sort_keys=True, separators=(",", ":"))` + newline: keys sorted by code point, no spaces, strings
  escaped with `\uXXXX` for non-ASCII (ensure_ascii default), `true/false/null`.
- Floats: Python repr = shortest round-trip digits (`std::to_chars` shortest), then Python's layout: exponent form
  when the decimal exponent is < -4 or >= 16 (`1e-05`, `1e+16`), otherwise positional, and `.0` appended to integral
  values (`1.0`, `2.5`). Ints stay ints (`bar`, `tick`).
- `round(x, 12)`: CPython rounds correctly by the decimal value of the double (round-half-even on the exact binary
  value); implemented as: format with 17 significant digits is not enough, so use the exact decimal expansion of the
  double (long division over its 53-bit mantissa) and round at 12 places, then parse back. Written from the CPython
  documentation of `round()` and `float.__repr__`.
- `sum()` of floats in CPython 3.12 uses compensated (Neumaier) summation; the Pearson code sums integer-valued and
  2-decimal values, and the port uses the same compensated sum written from the CPython 3.12 "What's New" note, so
  results are bit-equal where the reference is.
- Fallback declared now (R6): if a correlation still differs in the last bit, MG-1050 compares `score`, `margin` and
  runner-up `score` at relative 1e-12; every other field byte-exact.
- Shared derivation: the product has its own CPython emulation (`py_sum.h`, `pyjson`); the oracle does not include
  them (guard rule (a) forbids `py_sum.h` by name) and writes its own from the CPython documentation.

## R4 No shared helper with MG-1047's oracle

- Decision: `tests/oracles/theory/pyout.cpp` is this oracle's own; it does not link MG-1047's `out.cpp` (different
  number layout: MG-1047 prints shortest round-trip without Python's `.0`).
- Shared oracle infrastructure: only `metric_family/json.cpp` (as every oracle).

## R5 Goldens (R3)

- Source of expected values: definitions worked examples (3a.., 7a-7c, 11.x, 12a-12d) cited by number, and new hand
  passages with the working written in the expected file (interval arithmetic, pitch-class counts, Pearson sums to 4
  decimals). Written before the oracle code; pinned by `contract/manifest.sha256`.
- Metadata trap: E major scale notes with `key: {tonic_pc: 2, mode: minor}` and a chord map: `key.estimate` = E major
  (scores by hand), tonal findings carry key D minor in their evidence.
- Dorian: D E F G A B C D with D weighted; hand Pearson gives the ranking (expected: C major or D minor first, with a
  small margin); the golden records first, runner-up and margin to 4 decimals and marks the case modal-ambiguous in its
  note; no "dorian" output exists.

## R6 Mutation switches (`--plant`)

| Switch | Defect | Goldens it must break |
|---|---|---|
| interval | interval class (|h| + 1) mod 12 | parallel fifths/octaves goldens |
| rotation | profile rotated (pc + tonic) instead of (pc - tonic) | 12d (G major) |
| voice-order | role order recomputed from mean pitch | crossing golden |
| cadence-order | cadence table rows checked bottom-up | PAC golden (becomes IAC or none) |

## R7 Guard additions (S18, after MG-1047 and MG-1048)

- Forbidden names: `checkers.h`, `checkers_cadence_v2.h`, `checkers_harmony.h`, `fixtures.h`, `preprocess_v2.h`,
  `theory.h`, `key_estimate.h`, matched by file name on any include path, the same rule as MG-1047's (a). Generic
  names (`fixtures.h`, `theory.h`) are therefore never used for oracle files (the plan's file names avoid them; an
  existing oracle that used one would be found on the first guard run and renamed in this feature). Planted case:
  `strict_theory_header` includes `key_estimate.h` from a local stub.
- Comparison set for shared constants of the theory folder: `src/theory/*.cpp`, `src/analysis/key_estimate.cpp`.
  Expected effect nil (profiles have at most 3 significant digits).

## R8 Open questions for research (R7 review)

- Ruling on the shared definitions text (by design) and on profiles transcribed from open implementations.
- Ruling on the dev fixtures being made by the product generator (`src/theory/fixtures_v1.cpp`); MG-1050 uses them.
