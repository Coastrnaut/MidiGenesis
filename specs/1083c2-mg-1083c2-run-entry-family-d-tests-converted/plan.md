# Implementation Plan: Run entry family D Python tests converted (MG-1083c2)

**Branch**: `round8/mg-1083bcd-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

tests/r6/r7/run_entry_check.py, run_rendering_check.py and test_runner_context.py (CTests evidence.r7_run_entry,
evidence.r7_run_rendering, research.r7_runner_context) become one C++ program `r7_run_harness` (runner mg_core_tests,
source tests/r6/r7/run_harness.cpp) with three cases (`--case run_entry|run_rendering|runner_context`). The old side
stays the export's run_experiment.py (MG_R7_ORACLE_RUNNER), launched as a Python subprocess; the new side stays
`mg_evidence run` with the repository's run_experiment.py as the analysis-step host. The planted root comes from the
existing C++ port of plant.py, moved unchanged from tests/r6/runner/runner_harness.cpp into the shared test header
tests/harness/plant_root.h (namespace mgh::plant), which runner_harness.cpp then includes. The planted analyses stay
Python: run_routes_analysis.py stays a file (fixture of E93's slot), the stand-in analysis texts become C++ raw string
literals written into the planted root. Each old check gets an id (RE-nnn, RR-nnn, RC-nnn) printed as `FAIL <id> ...`.
Proof: an evidence mutation runner runs old and new against the unmutated export and copies with one planted change in
run_experiment.py; all verdicts must agree before the three harness files are deleted.

## Technical Context

**Language/Version**: C++20 (test program), CMake 3.25+
**Primary Dependencies**: tests/harness (mg_test_harness: subprocess, files incl. sha256, test-only JSON + canonical);
no product library
**Subjects (subprocesses)**: `mg_evidence run|equiv compare|result wording` (new side); the export's run_experiment.py
through Python (old side); the repository's run_experiment.py (analysis-step host and the O5 wording oracle); freeze.py
(planting, retained); git (planted registered roots and the git-status diagnostic)
**Testing**: the three CTests; targeted runs through the test token at -j 4; mutation runs on oracle copies (about
50 s per mutant for all three cases and both sides)
**Target Platform**: Windows x64 (record), Linux/macOS dev; std::filesystem paths only
**Constraints**: offline; planted roots in fresh temp folders; no holdout path; no Python harness code inside the C++
program (Python texts are planted analyses or the one-line O5 oracle call)
**Scale/Scope**: 3 tests, 248 old checks per run (137 + 95 + 16), about 70 runner pairs

## Constitution Check

- I Native toolchains: C++/CMake test, the Python harnesses removed; Python runs only as the oracle export, the
  retained runner/freeze scripts and planted analyses (inputs of the subject) - PASS.
- II Offline/deterministic: fixed --clock, planted roots, dev binaries - PASS.
- V Test-first, evidence-backed: assertion maps, side-by-side and mutation logs before deletion - PASS.
- VI Honest quality: expected values hand-written or the oracle's outputs; no check silently dropped - PASS.
- VII Provenance: no frozen record, registration, deviation or pinned file touched - PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
tests/harness/plant_root.h                      # new: Planted, PlantOpts, Env and their helpers (moved verbatim)
tests/r6/runner/runner_harness.cpp              # includes plant_root.h; moved definitions removed (no behaviour change)
tests/r6/r7/run_harness.cpp                     # new: cases run_entry, run_rendering, runner_context
tests/r6/r7/run_routes_analysis.py              # kept: planted analysis (fixture), docstring names the new harness
tests/evidence/CMakeLists.txt                   # mg_r7_converted_test(r7_run_harness); r7_run_entry/_rendering commands
tests/r6/experiments.cmake                      # research.r7_runner_context command
tests/r6/r7/{run_entry_check,run_rendering_check,test_runner_context}.py   # deleted after the proof
tests/governance/r8/{python_census,family_d,family_d_slices,mg965_reconciliation}.tsv
specs/1083c2-.../evidence/                      # assertion maps, old/new runs, mutation runner + logs, targeted log
```

**Registration**: the program is declared once (in tests/evidence/CMakeLists.txt, inside the existing Qt-host
condition), and research.r7_runner_context in tests/r6/experiments.cmake uses the same program through mg_core_tests
(registered after tests/evidence in the configure order; checked in implement, otherwise the declaration moves to a
place both see).

**Structure Decision**: one program for the three tests: run_rendering and runner_context reuse run_entry's Case
(pair, tree, diff) as they imported it before. The plant port is shared rather than copied (FR-006).

## Complexity Tracking

None.
