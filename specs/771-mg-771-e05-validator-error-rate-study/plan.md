# Implementation Plan: E05 validator error-rate study

**Branch**: `feat/mg-765-781-album-seq-exp` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E05 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E05`): a new registered analysis
scripts/experiments/e05/analysis.py generates the 900 labelled items from the 24 R6-004 songs with the frozen edit rules
of contracts/e05-classes.md, runs `studio plan lint --mgl <item>` on each and `studio plan apply --mgl <item> --input
<song> --replace --dry-run` on each invalid item, and reports the false-pass rate (primary: Wilson interval, raw
one-sided exact binomial p against 0.05, MDE), false rejects, per-class rates, internal-error rejects and patch-path
visibility (per-class.json, items.json). Pre-built before MG-769: the test drives the analysis on a simulated studio CLI
and runs it with the slot's binaries over a bounded item set; the real entry's dry run on a planted root ends
`not_run: method_not_validated` while MG-721 is not on main.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context; stats.py (`wilson`, MG-721 `binomial_exact`); studio CLI
(`plan lint`, `plan apply`)
**Storage**: results/E-05/ (result.md, per-class.json, items.json) on the run of record
**Testing**: `research.r6_e05` (tests/r6/e05/test_e05.py, tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: 900 lint + 600 apply calls (about 5 minutes); test within 600 s
**Constraints**: no src/ change; offline; no process or socket module in the analysis
**Scale/Scope**: about 200 lines of analysis (generator included), about 170 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD: PASS. Python only in scripts/experiments and tests: PASS.
- No fabricated evidence: PASS (dry runs never of record; run of record open). Fixture hashes preserved (songs read
  only; items are written to the run's output folder).

## Registered analysis (from E05, entry sha256 `3f5b21d2…a635`)

Seeded edits of known-valid songs: 12 invalid and 6 valid-but-unusual classes, 50 items per class, labels from
construction. Primary: overall false-pass rate on the 600 invalid items; one-sided exact binomial test against 0.05
(H1 below), raw p recorded, Holm once in R6-090 within C05-R2; Wilson intervals; per-class rates without tests.
Secondaries: false-reject rate on valid items, per-class rates, patch-path visibility. Methods exact_binomial,
wilson_ci; fallback wilson_ci. Support predicate `holm_p < 0.05 and false_pass_rate < 0.05`. Falsifier: Wilson upper
bound above 0.05. Exclusions: crashes and timeouts only.

## Project Structure

```text
scripts/experiments/e05/analysis.py
scripts/experiments/README.md                  (E05 row)
tests/r6/e05/test_e05.py
tests/r6/experiments.cmake                     (research.r6_e05)
tests/r6/end_user_paths/honesty-reasons.json   (test_e05.py)
specs/771-.../contracts/e05-classes.md
```

## Design

1. `discover(catalog)`: `plan lint` and `plan apply`; otherwise `not_estimable`.
2. `items(root)`: for class c (index k, 18 classes, invalid first) and i in 0..49: song (i mod 24)+1 onward, rng
   `random.Random(20261203 + 1000 * (k + 1) + i)`, edit rule of c; a rule returning None or the same text moves to the
   next song. Writes each item to `ctx.out_dir/items/<class>-<i>.mgl`; items.json lists class, label, song, seed,
   sha256.
3. Per item: lint exit -> passed (0), rejected (2..10, with exit 1 flagged internal), technical failure (None or
   outside 0..10: `ctx.exclude`). Invalid items also go through `plan apply --dry-run`.
4. Primary over the observed invalid items: k false passes of n; `stats.wilson(k, n)`; p = `stats.binomial_exact(k, n,
   0.05)["p_less"]`; MDE = 0.05 - p1 with p1 the largest rate whose power (P[K <= kcrit]) is at least 0.8, kcrit the
   largest k with P0[K <= k] <= 0.05.
5. Outcome order (spec FR-005): not_estimable, support (p < 0.05 and rate < 0.05), contrary (Wilson upper > 0.05),
   null.
6. per-class.json: rows {class, label, n, observed, passed, rejected, internal, excluded, rate, wilson} plus patch
   path {n, visible, rate, invisible: [items]}.

## Complexity Tracking

None.
