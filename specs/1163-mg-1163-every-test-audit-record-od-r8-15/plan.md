# Implementation Plan: Every-test audit record (OD-R8-15)

**Branch**: `round8/specs` (spec folder `specs/1163-mg-1163-every-test-audit-record-od-r8-15`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1163-mg-1163-every-test-audit-record-od-r8-15/spec.md`

## Summary

Add `mg_repo_check test-audit` (`--write`, `--check`, `--slowest`, `--census FILE`, plus `--tiers FILE` and
`--dispositions FILE`) over one versioned table, `tests/test-audit.tsv`: one row per test x configuration of the MG-1005
census (`census.tsv`, schema `mg.test_census/1`), with a stable `AUDIT-NNNNN` id, facts columns copied from the census
and review columns written only by people. `--write` keeps existing ids and review columns byte-equal, adds new pairs
and marks vanished pairs `not in census`. `--check` fails on missing, duplicate or structurally broken rows, on tier
entries naming unknown audit ids, and (when the header says `signoff_required: yes`) on unsigned rows. MG-1014's
deferred tier pass gains one output file, `<build>/tiers/entries.tsv`, so the check can read every tier entry's
DISPOSITION id. CTest `governance.test_audit_complete` runs planted cases and the real table against the current
build's census.

## Technical Context

**Language/Version**: C++20 in `mg_repo_check` (standard library only); CMake for the tiers output and the test driver

**Primary Dependencies**: `tools/repo_check/checks/test_census.cpp` (census columns and key), `tools/repo_check/checks/dispositions.cpp` (MG-1004 table reader), `tests/tiers.cmake` (MG-1014 deferred pass)

**Storage**: `tests/test-audit.tsv` (versioned, UTF-8, tab-separated, header lines then rows)

**Testing**: CTest `governance.test_audit_complete` (`cmake -P tests/governance/r8/test_audit.cmake`), planted census and table fixtures under `tests/governance/r8/test_audit/`

**Target Platform**: Windows x64 of record; Linux and macOS CI (no platform code)

**Project Type**: repository check tool

**Performance Goals**: `--check` under 5 s on about 2,000 rows

**Constraints**: reads the census and the table only; builds nothing and runs no test (Edge Cases); never writes review columns; ids never reused; plain text only, no regex needed to read the table

**Scale/Scope**: one subcommand file, one table (about 2,000 rows per configuration at delivery), one tiers output line per entry, one test

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20 in the existing tool |
| II Deterministic | PASS | rows sorted by id; regeneration byte-stable |
| III Safe integrations | N/A | no provider |
| IV MIDI correctness | N/A | |
| V Test-first evidence | PASS | each planted defect must fail the check before the check exists; this feature is the record OD-R8-15 asks for |
| VI Honest claims | PASS | unsigned rows are counted and printed; "unknown" disposition never moves a test |
| VII Provenance | PASS | sign-off names a reviewer and a date |

## Project Structure

### Documentation (this feature)

```text
specs/1163-mg-1163-every-test-audit-record-od-r8-15/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/test-audit.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/test_audit.cpp    # the subcommand
tools/repo_check/CMakeLists.txt           # source added
tests/governance/r8/repo_check_subcommands.txt  # test-audit added (MG-1028 rule)
tests/tiers.cmake                         # deferred pass also writes <build>/tiers/entries.tsv (test, tier, disposition)
tests/test-audit.tsv                      # the table
tests/governance/r8/test_audit.cmake, tests/governance/r8/test_audit/   # driver and planted fixtures
tests/governance/CMakeLists.txt           # registers governance.test_audit_complete; dispositions.json row added (MG-1004 rule)
```

**Structure Decision**: a new `mg_repo_check` subcommand beside `test-census` and `dispositions`, so facts come from
the census and governance review facts from MG-1004's table without a second copy.

## Dependency note

Predecessors MG-1005 and MG-1004 are pending on the ledger; their tools are on this branch. MG-1014 owns
`tests/tiers.cmake`; the one added output file is coordinated with its owner (divergence note in the evidence).

## Phase 0 and Phase 1 outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/test-audit.md](contracts/test-audit.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
