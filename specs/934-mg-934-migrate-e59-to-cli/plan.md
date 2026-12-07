# Implementation Plan: Migrate E59 trivial-generator contrast to the CLI with its equivalence proof

**Branch**: `feat/mg-930-934-migration-wave1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/934-mg-934-migrate-e59-to-cli/spec.md`

## Summary

E59's 386-line analysis.py becomes a step list of about 90 lines: realise each reference with the old snapshot call;
for each realised reference, kind and seed call `studio lab control --kind constant|arpeggio|random --like REF.mid
--seed S --out controls/<unit>.mid` (MG-919; declared calls replacing write_smf/make_control/shape); keep the controls
as songs; `metrics card --all`; `analyze --all --input` per item; recorded plans selected through corpus.py, realised
and scored as today; write steps.json; call `mg_evidence entry analyze --entry E59`. The C++ writes controls.json from
the recorded control results, builds the item values from the recorded analyze envelopes, and computes the tables,
bootstraps, secondaries and outcome.

## Technical Context

**Language/Version**: C++20 (MSVC), Python 3.12 step list
**Primary Dependencies**: shared entry command (MG-930 D1-D9), `studio lab control` (MG-919), mg_core statistics
(MG-899/901/902: aucMannWhitney, drawIndices, drawClusterUnits, quantile7, median, RandomStream), MG-909 recording,
MG-907 equiv
**Storage**: run folder (listing, recorded stdout, steps.json, refs/, controls/, recorded/, controls.json,
per-metric.json, result.json, songs/)
**Testing**: `research.r7_equiv_e59`, `research.r6_e59` (35 assertions, load path only)
**Target Platform**: Windows x64; portable C++
**Project Type**: CLI tooling plus experiment script
**Performance Goals**: a dry run of 3 songs x 3 kinds x 3 seeds within 900 s (10,000 resamples per bootstrapped row)
**Constraints**: S, I, P inputs; byte-identical controls and run files; Qt-free; offline
**Scale/Scope**: about 90 Python lines, about 500 C++ lines (e59.cpp)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | pass |
| II Offline, deterministic | pass: bootstrap seeded with BOOT_SEED through the RandomStream port; no network |
| III Modular | pass: mg_evidence links mg_core; `lab control` is a studio command (MG-919) |
| IV MIDI correctness | pass: controls written only by `lab control`, proven byte-identical to the old writer |
| V Evidence | pass: three pinned tests, refusals, equivalence report e59.md |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/entries/e59.cpp                  # constants, controls listing, items, tables, bootstrap, outcome
scripts/experiments/e59/analysis.py             # step list
tests/evidence/entries/e59/                     # dev captures (snapshot, lab control, analyze, analyze --composite, cards)
tests/evidence/entries/test_entries.cpp         # E59 cases (pins, refusals, describe, overrides)
tests/r6/e59/test_e59.py                        # load path only
docs/lab/engineering/rounds/round7/equivalence/e59.md
```

**Structure Decision**: as MG-930..933.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| A bootstrap loop in e59.cpp rather than one `studio stats bootstrap` call | the old loop draws ref and ctrl from one stream per row with its own rank AUC; the generic bootstrap draws differently | a generic call would change every interval and share |
