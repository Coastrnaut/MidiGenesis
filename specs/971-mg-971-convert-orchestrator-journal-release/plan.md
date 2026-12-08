# Implementation Plan: Convert the orchestrator, journal, release and evidence-build harnesses to C++/CTest

**Branch**: `feat/mg-970-973-evidence-harnesses` (group HB) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

MG-971 converts twelve Python harness files (seventeen CTests, 175 assertion sites) of tests/r6/pipeline/orchestrator,
tests/r6/pipeline/resume, tests/r6/release and tests/r6/evidence_build to C++ programs on the `mg_core_tests` runner
that run `mg_evidence run-all|release|build|registry` as subprocesses, reusing MG-970's HB shared code and adding:

1. `tests/r6/hb/pyrandom.h`: a test-only reimplementation of Python's `random.Random` for integer seeds (MT19937,
   `init_by_array` over the 32-bit words of the seed, `getrandbits`, `_randbelow` by rejection, `randrange`, `randint`,
   `choice`), with a self-check against hand-written draws recorded from CPython (seeds 1..3 and 20261203) that runs at
   the start of every program using it. Used by the kill-point census here and the drift study in MG-973.
2. `tests/r6/hb/proc_tree.{h,cpp}`: detached start of a command with stdout/stderr to null, poll of a pause file for a
   `PAUSED ` line until a deadline, tree kill through the HA Session (job object on Windows, process group on POSIX), 300 s wait
   for the pause point (drift note in spec.md).
3. `tests/r6/hb/hb_planted_repo.{h,cpp}`: scratch git repositories, ledger and evidence-build record writer for the
   evidence-build tests (counterpart of tests/r6/evidence_build/planted.py), running `git` and `mg_evidence build`
   as subprocesses.
4. **Converted programs** ([contracts/converted-tests.md](contracts/converted-tests.md)):
   tests/r6/pipeline/orchestrator/pipeline.cpp (mode plan|order|not_run|reuse), tests/r6/pipeline/resume/
   {journal_atomic,journal_resume,journal_torn_record,journal_kill_points}.cpp, tests/r6/release/release.cpp (mode
   complete|verify|reuse), tests/r6/evidence_build/evidence_build.cpp (mode record|after_products|configurations).
5. **Registrations** switched in place: tests/r6/experiments.cmake (pipeline, journal, evidence build) and
   tests/r6/release/release.cmake (release), same names, labels, RUN_SERIAL, timeouts, pass patterns, `--scratch`
   folder and `Python3_FOUND` guard, through `mg_r7_converted_test`.
6. **Proof** in `evidence/` as MG-970 (maps per old file, mutation case files per area, snapshots, fixture hashes of
   plan-golden.json, fixtures/entries.md and the analyses).
7. **Removal**: old test files with their replacements; `resume_common.py` with the last journal file;
   `tests/r6/evidence_build/planted.py` with the last evidence-build file; `test_reproduce.py` with test_release.py
   (its last importer); `pipeline_plant.py` stays while tests/r6/runner or other Python imports it (checked by grep at
   implement; deleted here only if no importer remains); the fixture analyses e81-e87 and entries.md stay (T4).

Drift against main 2026-12-08: see spec.md "Drift against main" (kill-point shards, single-tool
conversion, Session tree kill, HB built here, registry check/write, `if(TARGET mg_evidence)` guard, `--source`).

## Technical Context

**Language/Version**: C++20; CMake >= 3.25
**Primary Dependencies**: MG-966 mg_test_harness; MG-970 tests/r6/hb; `mg_evidence`, `git` and Python (fixture
analyses, old side) as subprocesses
**Storage**: scratch folders and scratch git repositories under the build tree
**Testing**: the seventeen CTests; HA mutation driver, map lint, property comparison
**Target Platform**: Windows x64 of record; Linux compile path for proc_tree
**Project Type**: test conversion
**Performance Goals**: kill-point census within 3600 s under load as today (60 cycles); others within 900/300 s
**Constraints**: T1, T2 (kill-point shards keep PROCESSORS 2, `--shard K/4`), T4, OK-line rule, D/S/P inputs, no network, no holdout
(the after-products scan builds its needles from split string pieces)
**Scale/Scope**: 7 programs (~1,700 lines), 3 shared additions (~500 lines), 17 registrations, 12 maps

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic; mg_core untouched | pass |
| III No provider or network | pass |
| V Evidence-backed (maps, mutation logs, snapshots) | pass |
| VI Honest quality (OK line only after the expected verdict) | pass |
| VII Provenance and privacy | pass |
| Tooling is C++ and CMake | pass |

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/971-mg-971-convert-orchestrator-journal-release/ plan.md research.md data-model.md quickstart.md contracts/ evidence/ checklists/
tests/r6/hb/ pyrandom.h, proc_tree.h/.cpp, hb_planted_repo.h/.cpp   (added to MG-970's folder)
tests/r6/pipeline/orchestrator/pipeline.cpp
tests/r6/pipeline/resume/journal_atomic.cpp, journal_resume.cpp, journal_torn_record.cpp, journal_kill_points.cpp
tests/r6/release/release.cpp, release.cmake
tests/r6/evidence_build/evidence_build.cpp
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json
```

**Structure Decision**: as MG-970; one program per old file, multi-mode programs where one old file backs several
CTests (release, evidence build) or several old files share one helper set (orchestrator).

## Dependencies and ordering

- Work: MG-966; MG-970's hb_pipeline_root and hb_evidence (same branch, implemented first).
- Gating: MG-950 (run-all and journal), MG-955 (release), MG-916 (build freeze/check), with MG-908 (registry check)
  and MG-915 (preflight) before them.
- Chore C31 baseline as MG-970.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Test-only Python-compatible generator | The census and the drift study must pick the same points as the old tests for any label count | Pinned draws break when the reference label count changes; linking the product's MT19937 port would tie the test to the stats library |
| Tree kill helper | The census kills the orchestrator with its children | The HA run helper is synchronous only |
