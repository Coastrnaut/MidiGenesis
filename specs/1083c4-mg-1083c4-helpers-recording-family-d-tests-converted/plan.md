# Implementation Plan: Helpers and recording step family D Python tests converted (MG-1083c4)

**Branch**: `round8/mg-1083bcd-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

research.r7_recording_step moves from tests/r6/r7/test_recording_step.py to a C++ program `r7_recording_harness`
(runner mg_core_tests, source tests/r6/r7/recording_harness.cpp). The planted root comes from the shared port of
plant.py (tests/harness/plant_root.h, `Planted` with the studio binaries copied), its E93 analysis replaced by
tests/r6/r7/planted_e93.py and the frozen file rewritten with `freeze.py --write` (setup, as before). The program dry
runs E93 through the repository's run_experiment.py (seed 7, fixed clock) and checks the run folder's files (part a),
then runs the residual Python part (the same path, reduced to parts b and c: five refusals through read_recorded and
Context.recorded, two call-log cases through call_log_difference) as `python -I test_recording_step.py --run <run
folder>`, and finally the E35 baseline comparison `mg_evidence equiv run` (part d). Each old `expect` gets an id
RS-nnn (compiled) or RR-nnn (residual). Pass line unchanged: `r7_recording_step: OK (5 refusals, 2 call-log cases,
baseline 3b357b5b3 <verdict>)`. research.r7_helpers is not converted: all its assertions call run_experiment.py and the
old e02/e43 copies in-process; its census row becomes pending MG-1084. planted_e93.py (a planted analysis the runner
executes) and residual_template.py (MG-975 kit template) become pending MG-1085; plant.py and oracle_runner.py stay
while imported and move off slice c4. Proof: a mutation runner clones this branch's commit into scratch, commits one
planted change of run_experiment.py in the clone, and runs the old and the new test with the clone as the repository
root; plus paired expected-value mutants for the baseline part.

## Technical Context

**Language/Version**: C++20 (test program), CMake 3.25+
**Primary Dependencies**: tests/harness (mg_test_harness: subprocess, files, sha256, test-only JSON, plant_root.h);
no product library
**Subjects (subprocesses)**: run_experiment.py (dry run), freeze.py (setup), the residual Python part, `mg_evidence equiv
run` (baseline), git (through the evidence tool's worktrees)
**Testing**: research.r7_recording_step and research.r7_helpers; targeted runs through the test token at -j 4
**Target Platform**: Windows x64 (record), Linux/macOS dev; std::filesystem paths only
**Constraints**: offline; planted roots in fresh temp folders; baseline revision from git history; no holdout path;
the live run_experiment.py never edited
**Scale/Scope**: 1 test converted (225 lines), 1 reclassified; mutation runs about 10 trees

## Constitution Check

- I Native toolchains: C++/CMake test; Python runs only as the subject runner, its frozen-file writer, the planted
  analysis and the residual in-process part pending its subject's retirement - PASS.
- II Offline/deterministic: dev binaries, seed 7, fixed clock, planted inputs - PASS.
- V Test-first, evidence-backed: assertion map, side-by-side and mutation logs before the old file is reduced - PASS.
- VI Honest quality: expected values hand-written; residual kept and named instead of dropped - PASS.
- VII Provenance: no frozen record, registration, deviation or pinned file touched; live runner untouched - PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
tests/r6/r7/recording_harness.cpp                # new: parts a and d, runs the residual for b and c
tests/r6/r7/test_recording_step.py               # reduced to parts b and c (--run DIR), after the proof
tests/r6/experiments.cmake                       # mg_r7_converted_test(r7_recording_harness); add_test command
tests/governance/r8/{python_census,family_d,family_d_slices,mg965_reconciliation}.tsv
tests/r6/end_user_paths/honesty-reasons.json     # only if a name changes (test_recording_step.py stays)
specs/1083c4-.../evidence/                       # assertion map, old/new runs, mutation runner + logs, targeted log
```

**Registration**: mg_r7_converted_test(NAME research.r7_recording_step PROGRAM r7_recording_harness RUNNER
mg_core_tests SOURCES tests/r6/r7/recording_harness.cpp ALLOW_INCLUDES ALLOW_LINKS FIXTURES tests/r6/runner/fixtures
tests/r6/r7/planted_e93.py OLD_HARNESS tests/r6/r7/test_recording_step.py SUBPROCESS_SCRIPTS
scripts/experiments/freeze.py scripts/experiments/run_experiment.py tests/r6/r7/test_recording_step.py) inside the
existing `if(TARGET mg_evidence AND TARGET midigenesis_ws)` block; add_test keeps name, label, 1800 s timeout,
environment and pass regex.

**Structure Decision**: a separate small program rather than a case of r7_run_harness: different options (the old
--midigenesis/--studio-core/--evidence contract) and no oracle export.

## Complexity Tracking

None.
