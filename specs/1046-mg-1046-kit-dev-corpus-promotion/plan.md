# Implementation Plan: Kit dev corpus, regression check and promotion record (MG-1046)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

KIT-06 in `mg_evidence`: the versioned dev corpus `kit-dev` v1 (12 synthetic briefs, 8 dev and 4 withheld), corpus
loading and diff, `kit regress` with two independent event diagnostics, `kit promote` writing write-once
`mg.kit.promotion/1` records with evidence-level rules, and `kit report` grouped by corpus version. Pipelined:
implement after MG-1045.

## Technical Context

**Language/Version**: C++20, standard library only.

**Primary Dependencies**: MG-1042 definition loader (corpus reference, `purpose`), MG-1043 `kit plan`/`kit run` and
the operation table (test-only `planted_boundary/1`), MG-1044 records (attempt ids, sha256), MG-1045 `kit check`
and packet key; mg_core `readSmf` for the diagnostics.

**Storage**: `resources/kit/corpus/kit-dev-v1.json`, `resources/kit/corpus-exclusions.json`; records where named.

**Testing**: `tests/evidence/kit/promote.cmake`; planted v2 corpus and planted records under
`tests/evidence/kit/promote/`.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: CLI tool commands plus data files.

**Performance Goals**: a 12-brief baseline run under 60 s in Release on the dev machine.

**Constraints**: offline, deterministic; `planted_boundary/1` compiled only into the test operation table; no score
field anywhere.

**Scale/Scope**: about 900 lines of C++ in 4 files; 2 data files; about 25 fixtures.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | standard C++ | pass |
| II Offline, deterministic | spy transport, fixed seeds, sha256 corpus | pass |
| III Modular, safe | F19 lifecycle stays in MG-1069; records write-once | pass |
| IV MIDI correctness | diagnostics from note tuples | pass |
| V Test-first evidence | planted defects and corpora | pass |
| VI Honest quality | no universal score; evidence level limits claims | pass |
| VII Privacy, no imitation | synthetic briefs; exclusion list | pass |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/kit/promote/corpus.cpp     load, validate, diff (mg.kit.corpus/1, mg.kit.corpus_change/1)
tools/evidence/kit/promote/regress.cpp    kit regress (diagnostics, comparability)
tools/evidence/kit/promote/promote.cpp    kit promote (record rules, write-once, base check)
tools/evidence/kit/promote/report.cpp     kit report (group by corpus version)
resources/kit/corpus/kit-dev-v1.json      12 synthetic briefs, splits
resources/kit/corpus-exclusions.json      exclusion names
tests/evidence/kit/promote.cmake          modes corpus, determinism, regress, promote, drift
tests/evidence/kit/promote/               v2 corpus, planted records, expected.json
```

**Structure Decision**: `tools/evidence/kit/promote` and the dev corpus under `resources`, as the plan entry names.

## Test plan

| Test | Covers |
|---|---|
| `evidence.r8_kit_prom_corpus` | FR-001, FR-002, edge cases |
| `evidence.r8_kit_prom_determinism` | FR-003, SC-001 |
| `evidence.r8_kit_prom_regress` | FR-004, FR-005, FR-013, SC-002 |
| `evidence.r8_kit_prom_record` | FR-006, FR-007, FR-011, SC-003 |
| `evidence.r8_kit_prom_drift` | FR-008, FR-009, FR-010, SC-004 |

All pass on exit status only.

## Complexity Tracking

None.
