# Implementation Plan: Negative and positive controls N1-N4, P1-P2 (MG-1103)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

A 0 USD control generator in `mg_evidence` (`kit controls generate`) that writes N1, N2, N3 (k = 1, 2, 5), N4, P1
and P2 outputs per dev brief, and a comparison (`kit controls compare`) of product (`kit check`, MG-1045) and oracle
(MG-1102) values against research's pre-written expectation files. P3 is parked. Staging: N1 and N3 first.

## Technical Context

**Language/Version**: C++20, standard library plus mg_core SMF read/write.

**Primary Dependencies**: MG-1045 `kit check` (product values), MG-1050 O5 scope checks (MG-1049 key check), MG-1102
oracle (separate executable; read only through its output files), MG-1043 offline baseline operation and
`mg.kit.order/1`, MG-1059 scoped regeneration (P1).

**Storage**: control folder per run (MIDI outputs, `controls.json`), expectation files under
`tests/evidence/kit/controls/expect/` (research-written).

**Testing**: `tests/evidence/kit/controls.cmake` on the acceptance brief and planted cases.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: CLI tool commands.

**Performance Goals**: none.

**Constraints**: no link to oracle targets or `tests/oracles/**` includes (boundary test); deterministic; offline.

**Scale/Scope**: about 600 lines of C++ in 3 files; about 3 h engineering plus 2 h research.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | C++ | pass |
| II Offline, deterministic | 0 USD, seeded derangement | pass |
| III Modular | generator and oracle apart | pass |
| IV MIDI correctness | +1 semitone edits, range checked | pass |
| V Test-first evidence | expectations written before the run | pass |
| VI Honest quality | P1 defects reported, never adjusted | pass |
| VII Privacy | dev fixtures only | pass |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/kit/controls/generate.cpp   N1-N4, P1, P2 outputs and manifest
tools/evidence/kit/controls/derange.cpp    seeded derangement over brief ids
tools/evidence/kit/controls/compare.cpp    expectation vs product vs oracle
tests/evidence/kit/controls.cmake          modes n1n3, n2n4, p1p2, boundary, expectation
tests/evidence/kit/controls/               acceptance brief, P2 notes, expect/*.json
```

**Structure Decision**: `tools/evidence/kit/controls` as the plan entry names.

## Test plan

| Test | Covers |
|---|---|
| `evidence.r8_kit_ctl_n1n3` | US1, FR-004, SC-001 (N1 and N3 rows) |
| `evidence.r8_kit_ctl_n2n4` | US2, FR-003, SC-001 (N4), SC-002 |
| `evidence.r8_kit_ctl_p1p2` | US3, FR-008, SC-003 (P1 `not_run` until MG-1059) |
| `evidence.r8_kit_ctl_expect` | FR-005, SC-004 (`expectation_missing`, `expectation_changed`) |
| `evidence.r8_kit_ctl_boundary` | FR-007 (no oracle link or include) |

All pass on exit status only.

## Complexity Tracking

None.
