# Research: MG-949 (Round 7 M8, the extra wave)

Shared design: M1 D1-D9 (specs/930-mg-930-migrate-e02-to-cli/research.md) and M4 W1-W9
(specs/940-mg-940-migrate-e51-e48-e49-to-cli/research.md). Only what differs or is new for these six entries is here.

## X1. Oracle

- Decision: one export of `scripts/experiments` at 6e8d4b0bd81a80f8a7fb41328415fbc746e38094 (main at the branch point,
  before any M8 rewrite) as CTest fixture `evidence.r7_oracle_m8`; the six old tests and harnesses read it through
  `MG_R7_ORACLE`.
- Rationale: the old scripts import `stats.py` from their own tree (E35, E41, E46); one export serves all six.
- Alternatives: one export per entry (six identical trees, slower fixture setup).

## X2. Shared helpers

- Decision: m8common.h/.cpp beside m4common: Python truthiness of JSON values, the catalog id set read as the old
  `{c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}`, an object builder, not_estimable
  records, text-mode run-file writing listed in `written`, and an insertion-ordered dict for the old `{id: row}` maps.
- Rationale: the six analyses repeat these; a separate file keeps the M3/M6/M7 groups' files disjoint.

## X3. Step lists and E65's loop

- Decision: E34, E35, E36, E41 and E46 record every call up front (no call depends on a reply except the catalog gate
  and, for E35, the audit gate, which the step list keeps in the old order). E65 keeps the probe, the per-cell loop and
  the adherence-after-realisation rule in the step list and writes the re-targeted brief files (json.dumps indent=1, no
  sort, as the old `retarget`); the analysis reads the recorded replies per cell.
- Rationale: row O10 forbids record-everything-up-front where the next call depends on a reply.

## X4. Fixture reads

- Decision: E34's corpus manifest and E41's MG-715 verdict tables are read by the C++ analysis from the root in
  steps.json (as E42); E41's counterexample paths are shortened by the step list (`ctx.short`) into steps.json, since
  the runner's short() rule (root-relative or bare name) lives with the runner.
- Rationale: identical bytes; the shortening rule stays in one place.

## X5. Bounds and test-mode constants

- Decision: overridable constants: E35 PER_TOOL; E36 SEEDS; E41 CASES, SEED; E46 GRID, BARS, TRACKS, WARMUP,
  ITERATIONS; E65 BRIEFS and PRESET_LIMIT (null = every preset; a test-only bound equal to the old test's `[:1]` edit).
  The old side gets the same bounds by line edits of the oracle text (as the old tests already do).
- Rationale: B1 one source; equal bounds on both sides.

## X6. Required and optional keys (condition 10)

- Decision: the new code keeps the old script's `.get()` default for every key whose emitter can omit it (cited in the
  record); keys every emitter path writes on the success path are read with `need()` (exit 5) where the old script
  indexed them (`r["id"]`, `c["generated"]`), so a planted missing key gives the old KeyError's unit class (the run
  fails) in both. Keys the old script read with `.get()` whose emitter always writes them keep the old default and are
  listed as required-by-emitter with "old default kept, no difference on real-shaped input" in the record.
- Rationale: identical behaviour on every real-shaped input and on every planted case of the old tests.

## X7. E46 timings

- Decision: real smoke-grid runs compare structure (cells, stages, coverage, outcome, the listed files), never timing
  values; arithmetic is compared byte for byte on planted reports through the old test's simulated bench.
- Rationale: row E46 (D, P); timings differ between any two runs.

## X8. Python float formatting

- Decision: floats are written through mg::Json doubles, which pyDumps prints as Python repr; E46's cells.tsv prints
  `str()` of the bench values (pyStr) and `round()` uses pyRound; E46's least squares uses plain left-to-right sums
  (`sum()` over a generator of floats in CPython 3.12 is compensated: pySum).
- Rationale: byte-identical files.
