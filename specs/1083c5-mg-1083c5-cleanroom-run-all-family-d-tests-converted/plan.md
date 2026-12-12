# Implementation Plan: Clean room and run-all family D Python tests converted (MG-1083c5)

**Branch**: `round8/mg-1083bcd-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

tests/r6/r7/cleanroom_check.py (evidence.r7_cleanroom) and tests/r6/r7/run_all_check.py (evidence.r7_run_all) become
one C++ program `r7_pipeline_harness` (runner mg_core_tests, source tests/r6/r7/pipeline_harness.cpp) with two cases
(`--case cleanroom|run_all`). The planted roots come from the existing compiled ports: hb::PipelineRoot (pipeline_plant.py
Pipeline: entries, dependencies, git, registry, content root) and the clean-room helpers of MG-970
(tests/r6/pipeline/cleanroom/cleanroom_common.h: bundle pairs, `bundle write`, `cleanroom` runs, byte replace); the bundle
rewrite of cleanroom_planted_diff.cpp moves unchanged into that header so both programs share one copy. The old side
stays the pre-MG-964 evidence.py run as `python -I <launcher>` (launcher printed by tests/r6/runner/oracle_evidence.py,
as in c3); in commit mode the oracle library is copied into the planted root's scripts/experiments, as before. The new
side stays `mg_evidence cleanroom|run-all`. Each old check gets an id (CR-nnn, RA-nnn) printed as `FAIL <id>: ...`
(the clean-room fail regex "FAIL " still matches); the pass lines stay `r7_cleanroom: OK (<n> checks)` and
`r7_run_all: OK (<n> checks)`. Proof: a mutation runner (pattern of c3) runs old and new against the unmutated oracle
export and copies with one planted change in evidence.py; all verdicts must agree before deletion.

## Technical Context

**Language/Version**: C++20 (test program), CMake 3.25+
**Primary Dependencies**: tests/harness (mg_test_harness), hb_test_support (tests/r6/hb: PipelineRoot, runEvidence,
contentRoot, zip reader) and the clean-room header; no product library
**Subjects (subprocesses)**: `mg_evidence cleanroom|run-all|bundle write` (new side); the old evidence.py through Python
(old side, also the reference run of commit mode); git (planted roots); the fake and sleeping stand-in runners
(Python text written by the test, as before)
**Testing**: the two CTests; targeted runs through the test token at -j 4; mutation runs on oracle copies
**Target Platform**: Windows x64 (record), Linux/macOS dev; std::filesystem paths only
**Constraints**: offline; planted roots and synthetic fixtures in fresh temp folders; the O1 dry run reads the repository
registry only; no holdout path
**Scale/Scope**: 2 tests; old check counts recorded in evidence/old-run.txt

## Constitution Check

- I Native toolchains: C++/CMake test; Python runs only as the oracle, its launcher helper, the runner and the stand-in
  runner texts - PASS.
- II Offline/deterministic: planted roots, dev binaries, fixed clock, declared volatile fields only - PASS.
- V Test-first, evidence-backed: assertion maps, side-by-side and mutation logs before deletion - PASS.
- VI Honest quality: expected values hand-written or the oracle's outputs; no check silently dropped - PASS.
- VII Provenance: no frozen record, registration, deviation or pinned file touched - PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
tests/r6/r7/pipeline_harness.cpp                        # new: cases cleanroom, run_all
tests/r6/pipeline/cleanroom/cleanroom_common.h          # + rewrite() moved from cleanroom_planted_diff.cpp
tests/r6/pipeline/cleanroom/cleanroom_planted_diff.cpp  # uses the shared rewrite()
tests/r6/experiments.cmake                              # mg_r7_converted_test(r7_pipeline_harness)
tests/evidence/CMakeLists.txt                           # evidence.r7_cleanroom, evidence.r7_run_all commands
tests/r6/r7/{cleanroom_check,run_all_check}.py          # deleted after the proof
tests/r6/pipeline/cleanroom/{cleanroom_common,test_cleanroom_planted_diff}.py  # deleted (no importer left)
tests/governance/r8/{python_census,family_d,family_d_slices,mg965_reconciliation}.tsv
tests/r6/end_user_paths/honesty-reasons.json
specs/1083c5-.../evidence/                              # maps, old/new runs, mutation runner + logs, targeted log
```

**Structure Decision**: one program for the two tests (shared oracle and planting setup), registered next to the c3
program; properties unchanged.

## Complexity Tracking

None.
