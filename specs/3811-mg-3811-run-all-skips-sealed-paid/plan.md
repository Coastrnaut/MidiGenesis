# Implementation Plan: A full evidence run skips sealed and paid entries and records them as not run (MG-3811)

**Branch**: `feat/g-lab-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3811-mg-3811-run-all-skips-sealed-paid/spec.md`

## Summary

`run-all` without `--only` turns the ids the MG-2084 guard holds sealed or paid, and everything that depends on them,
into plan rows with decision `not_run`, so nothing later in the run can start or reuse them. The summary gets one new
block, `coverage`, and the bundle, the reproduction and the release copy that block and leave the skipped entries out of
what they count.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core (JSON); no Qt
**Storage**: existing run, reproduction and release files; new keys only when something sealed or paid was skipped
**Testing**: CTest through `mg_core_tests` on the planted pipeline root of tests/r6/hb (entries E81 to E87)
**Target Platform**: Windows x64 (of record), Linux, macOS
**Project Type**: CLI tool (tools/evidence)
**Performance Goals**: none; skipping only removes work
**Constraints**: offline; byte-identical output without a sealed or paid entry; evidence_registry.json, registry.json
and the entries unchanged
**Scale/Scope**: about 250 lines of C++, one test program

## Constitution Check

- I Native toolchains: portable C++; no Python added (the planted analyses exist). PASS
- II Offline, deterministic core: mg_core untouched, no network. PASS
- III Safe optional integrations: a paid entry is never started, so nothing can be sent. PASS
- V Proportionate verification: five planted tests, existing run, reproduction, bundle and release tests kept. PASS
- VI No unsupported claims: a partial set is named as partial in every report. PASS
- VII Provenance and privacy: the plan row and the summary keep the reason of each skipped entry. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3811-mg-3811-run-all-skips-sealed-paid/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/reports.md
└── checklists/
```

### Source Code (repository root)

```text
tools/evidence/coverage.h, .cpp          # the coverage block: build, read, one sentence for people
tools/evidence/status_guard.h, .cpp      # which ids of a full set are skipped, and why
tools/evidence/runall.cpp                # skip map, plan rows, status rows, resume check, summary block
tools/evidence/selfcheck.cpp             # the line that counts complete entries
tools/evidence/bundle.cpp                # coverage in the bundle manifest and the bundle command's answer
tools/evidence/reproduce.cpp, reproduce_track.cpp
tools/evidence/release.cpp
tools/evidence/record-schemas.json       # the new optional keys
tests/evidence/run_all_skips/run_all_skips.cpp
tests/evidence/status_guard/test_status_guard.cpp   # the full-set case of MG-2084 AC-1, replaced here
tests/r6/experiments.cmake               # registration beside the pipeline tests
tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

**Structure Decision**: the decision to skip is made once, before the plan; every later step reads the plan or the
summary, so no step has its own idea of what is skipped.

## Complexity Tracking

None.
