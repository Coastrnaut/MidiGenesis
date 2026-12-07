# Implementation Plan: Migrate E06 edit contracts to the CLI with its equivalence proof

**Branch**: `feat/mg-930-934-migration-wave1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/931-mg-931-migrate-e06-to-cli/spec.md`

## Summary

E06's 565-line analysis.py becomes a step list of about 110 lines. Per pair (frozen case set from `studio lab
lock-cases --mode e06`) the Python keeps the adaptive control flow (import, snapshot, lock add/remove, concurrent
change by the other principal, the case principal's proposal through `edit apply` or the MCP host, final snapshot) and
asks `mg_evidence entry step --entry E06 --step plan|propose|row` for every decision the old Python computed from song
data. The final `mg_evidence entry analyze --entry E06` writes cases-result.json and returns the result. The shared
entry command, recorded reader, overrides mode and run-file writer come from MG-930 (research D1-D9); E06 adds the
step mode and step files (research E1-E2 below).

## Technical Context

**Language/Version**: C++20 (MSVC), Python 3.12 step list
**Primary Dependencies**: shared entry command (MG-930), mg_core statistics (binomial exact, Wilson, binomial MDE:
MG-900), `studio lab lock-cases` (MG-922), MG-909 recording, MG-907 equiv
**Storage**: run folder (listing, recorded stdout, steps/ step files, steps.json, cases.json, cases-result.json)
**Testing**: `research.r7_equiv_e06` (C++ test program + cmake -P equivalence), `research.r6_e06` (load path only)
**Target Platform**: Windows x64; portable C++
**Project Type**: CLI tooling plus experiment script
**Performance Goals**: an 8-pair dry run within the 900 s CTest timeout
**Constraints**: S and P inputs only (synthetic songs on a planted root); byte-identical outputs; no Qt; offline
**Scale/Scope**: about 110 Python lines, about 500 C++ lines (e06.cpp)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | pass |
| II Offline, deterministic | pass: geometry and classification are pure functions of recorded files |
| III Modular | pass: mg_evidence links mg_core only; MCP calls stay through the runner's MCP path |
| IV MIDI correctness | pass: song data read from the studio's snapshot JSON, no new MIDI reader |
| V Evidence | pass: pinned, refusal and equivalence tests with the code; report e06.md |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/entries/e06.cpp                 # E06 constants, step plan|propose|row, final analysis
tools/evidence/entries/entry.cpp               # + `entry step` mode and step-file checks (shared, E1-E2)
scripts/experiments/e06/analysis.py            # step list
tests/evidence/entries/e06/                    # synthetic songs generator inputs, real captures, planted files
tests/evidence/entries/test_entries.cpp        # E06 cases
tests/r6/e06/test_e06.py                       # load path only
docs/lab/engineering/rounds/round7/equivalence/e06.md
```

**Structure Decision**: as MG-930; one new entry file plus the shared step mode.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| Per-pair analysis calls (3 per pair) | E06 decides its next studio call from the song data | computing all pair plans up front is impossible: the plan depends on the snapshot of a freshly imported workspace |
