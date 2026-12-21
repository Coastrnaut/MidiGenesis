# Implementation Plan: run-all refuses a closure with a sealed or paid entry (MG-2084)

**Branch**: `feat/g-evidence-checks` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2084-mg-2084-evidence-checks-mg-evidence-system-guard/spec.md`

## Summary

Add one small guard to `mg_evidence`: it reads the status records (the results registry by default, or
`--status-records FILE`), classifies entries as sealed (`not_run` + `holdout_sealed`) or paid (`provider_spend_usd` > 0),
and refuses `run-all` when its closure holds either, and `run --entry` when the entry itself is either, before anything is
written. No override exists. Research ruling (2026-12-20): a dated sealed list (`--sealed-list FILE`, default
`docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json` under `--root`) seals E43 and E63 without
editing registry.json; the guard fails closed when it is missing, unreadable or malformed.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core (JSON reader, file helpers); no Qt
**Storage**: reads one JSON file; writes nothing
**Testing**: one CTest driver program (`mg_evidence_status_guard_test`) linking mg_evidence_lib, calling the command line in
process on planted roots; exit code is the verdict (no PASS_REGULAR_EXPRESSION)
**Target Platform**: Windows x64 (of record), Linux, macOS
**Project Type**: CLI tool (tools/evidence)
**Performance Goals**: negligible (one small JSON read)
**Constraints**: offline; reads no run folder and nothing under a holdout folder; outputs byte-identical when not refused
**Scale/Scope**: about 150 lines of C++ plus a test driver

## Constitution Check

- I Native toolchains: portable standard C++ only. PASS
- II Offline, deterministic core: no network; mg_core untouched. PASS
- III Safe optional integrations: no provider path; the guard only prevents runs. PASS
- V Proportionate verification: planted cases for sealed, paid, unsealed, unrelated closure, single entry, malformed
  file. PASS
- VI No unsupported claims: the guard trusts the records and says so (spec Assumptions). PASS
- VII Provenance and privacy: holdout never read; tests synthetic. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2084-mg-2084-evidence-checks-mg-evidence-system-guard/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/status_guard.h      # sealed/paid classification and the closure guard
tools/evidence/status_guard.cpp
tools/evidence/runall.cpp          # --status-records; guard before preflight and output folder
tools/evidence/run.cpp             # --status-records; entry-only guard before the output folder
tools/evidence/runner_commands.cpp # option table of `run` (if declared there)
tools/evidence/CMakeLists.txt      # add status_guard.cpp
tests/evidence/status_guard/test_status_guard.cpp
tests/evidence/CMakeLists.txt      # evidence.status_guard_* tests
```

**Structure Decision**: one new source pair in tools/evidence beside runall.cpp; the two commands call it.

## Complexity Tracking

None.
