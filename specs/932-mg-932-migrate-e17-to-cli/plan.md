# Implementation Plan: Migrate E17 seam baseline to the CLI with its equivalence proof

**Branch**: `feat/mg-930-934-migration-wave1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/932-mg-932-migrate-e17-to-cli/spec.md`

## Summary

E17's 639-line analysis.py becomes a step list of about 100 lines. The Python keeps the preconditions, the per-plan,
seed and mode loop with the old studio calls (`--seed S` each), the transition-off snapshot, and the exploratory
variant loop; after each realisation it calls `mg_evidence entry step --entry E17 --step record` (record built by the
MG-921 seam-table core code from the recorded analyze envelopes and the SMF step file). The final `mg_evidence entry
analyze --entry E17` does the refusals, song tables, statistics, MG-766 check and plan scan, attribution, secondaries,
definability, bounds, sensitivity, strata, raw table and the exploratory block. The variant-set check
(manifest.sha256 against VARIANT_SET_SHA256) and the plan scan of the strategy catalog move into C++ too.

## Technical Context

**Language/Version**: C++20 (MSVC), Python 3.12 step list
**Primary Dependencies**: shared entry command and step mode (MG-930, MG-931), seam-table core (src/analysis/seam_table,
MG-921), mg_core statistics (MG-899 Wilcoxon/HL/TOST/sign, MG-902 bootstrap/Holm input), MG-909 recording, MG-907 equiv
**Storage**: run folder (listing, recorded stdout, steps/ SMF and record files, realised/ SMFs, raw table, result.json)
**Testing**: `research.r7_equiv_e17`, `research.r6_e17` (58 assertions, load path only)
**Target Platform**: Windows x64; portable C++
**Project Type**: CLI tooling plus experiment script
**Performance Goals**: a dry run of 4 dev plans x 2 seeds x 2 modes within 900 s
**Constraints**: D, P, I inputs; byte-identical outputs; Qt-free; offline
**Scale/Scope**: about 100 Python lines, about 700 C++ lines (e17.cpp)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | pass |
| II Offline, deterministic | pass: seeded bootstrap through the module's MT19937 port; no network |
| III Modular | pass: mg_evidence links mg_core (seam-table core is in mg_core) |
| IV MIDI correctness | pass: SMF read through the core SMF view MG-920/921 already use (smf.py semantics) |
| V Evidence | pass: six pinned tests, refusals, equivalence report e17.md |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/entries/e17.cpp                  # constants, step record, final analysis, variant set, plan scan
scripts/experiments/e17/analysis.py             # step list
tests/evidence/entries/e17/                     # dev captures, planted envelopes, SMF fixtures
tests/evidence/entries/test_entries.cpp         # E17 cases (pins, refusals, describe, overrides)
tests/r6/e17/test_e17.py                        # load path only
docs/lab/engineering/rounds/round7/equivalence/e17.md
```

**Structure Decision**: as MG-930/931.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| Records built from recorded envelopes, not by calling `lab seam-table` in the run | `--seed S` pin and row O10 keep the old calls | calling seam-table with `--seeds` would change the studio calls and break the pinned `--seed S` assertion |
