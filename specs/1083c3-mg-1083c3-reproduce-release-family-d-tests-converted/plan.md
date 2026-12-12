# Implementation Plan: Reproduce and release family D Python tests converted (MG-1083c3)

**Branch**: `round8/mg-1083bcd-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

tests/r6/r7/reproduce_check.py (CTests evidence.r7_reproduce and evidence.r7_reproduce_tracks) and
tests/r6/r7/release_check.py (evidence.r7_release) become one C++ program `r7_repro_harness` (runner mg_core_tests,
source tests/r6/r7/repro_harness.cpp) with three cases (`--case reproduce|tracks|release`). The planted pipeline root is
the existing compiled port tests/r6/hb (hb::PipelineRoot, hb::runEvidence, used by the converted r6_reproduce and
r6_release tests). The old side stays the pre-MG-964 evidence.py, run as `python -I <launcher>`; the launcher path is
printed by tests/r6/runner/oracle_evidence.py (kept, slice MG-1083c5), exactly as the CMake drivers already obtain it.
The new side stays `mg_evidence reproduce|release`. The setup steps (clean run-all, claims holm and table, tables
render) run through the oracle, as before. Each old check gets an id (RP-nnn, RT-nnn, RL-nnn) printed as
`FAIL <id> ...`; the pass lines stay `r7_reproduce: OK (<n> checks)`, `r7_reproduce_tracks: OK (<n> checks)`,
`r7_release: OK (<n> checks)`. The two helper files test_reproduce.py and test_release.py, whose own CTests were
converted by MG-970/MG-971, have no importer left and are removed with the two checks. Proof: a mutation runner runs
old and new against the unmutated oracle and copies with one planted change in evidence.py (MG_R7_ORACLE_RUNNER), plus
paired expected-value mutants for the tracks labels; all verdicts must agree before deletion.

## Technical Context

**Language/Version**: C++20 (test program), CMake 3.25+
**Primary Dependencies**: tests/harness (mg_test_harness: subprocess, files, sha256, test-only JSON) and
hb_test_support (tests/r6/hb); no product library
**Subjects (subprocesses)**: `mg_evidence reproduce|release` (new side); the old evidence.py through Python (old side,
also the setup steps); git (planted root commits and refs); oracle_evidence.py (launcher path only)
**Testing**: the three CTests; targeted runs through the test token at -j 4; mutation runs on oracle copies
**Target Platform**: Windows x64 (record), Linux/macOS dev; std::filesystem paths only
**Constraints**: offline; planted roots in fresh temp folders; no holdout path; no Python harness code inside the C++
program
**Scale/Scope**: 3 tests; old check counts per run are recorded in evidence/old-run.txt (baseline for the new run)

## Constitution Check

- I Native toolchains: C++/CMake test; Python runs only as the oracle, its launcher helper and the planted analyses
  (inputs of the runner) - PASS.
- II Offline/deterministic: planted roots, dev binaries, timing values listed not compared - PASS.
- V Test-first, evidence-backed: assertion maps, side-by-side and mutation logs before deletion - PASS.
- VI Honest quality: expected values hand-written or the oracle's outputs; no check silently dropped - PASS.
- VII Provenance: no frozen record, registration, deviation or pinned file touched - PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
tests/r6/r7/repro_harness.cpp                   # new: cases reproduce, tracks, release
tests/r6/experiments.cmake                      # mg_r7_converted_test(r7_repro_harness) beside r6_reproduce
tests/evidence/CMakeLists.txt                   # evidence.r7_reproduce, _reproduce_tracks, _release commands
tests/r6/r7/{reproduce_check,release_check}.py  # deleted after the proof
tests/r6/pipeline/reproduce/test_reproduce.py   # deleted (no importer left)
tests/r6/release/test_release.py                # deleted (no importer left)
tests/governance/r8/{python_census,family_d,family_d_slices,mg965_reconciliation}.tsv
tests/r6/end_user_paths/honesty-reasons.json
specs/1083c3-.../evidence/                      # assertion maps, old/new runs, mutation runner + logs, targeted log
```

**Registration**: the program is declared once in tests/r6/experiments.cmake (where hb_test_support is defined, inside
the existing `if(TARGET mg_evidence)` block); the three add_test calls stay in tests/evidence/CMakeLists.txt with the
same properties, now running `mg_core_tests r7_repro_harness --case ...` with the shared pipeline-test options.

**Structure Decision**: one program for the three tests: tracks reuses reproduce's setup as it imported it before.
The old OLD_HARNESS entries of the converted r6_reproduce and r6_release registrations keep naming their historical
files (provenance, as other converted tests do for removed files).

## Complexity Tracking

None.
