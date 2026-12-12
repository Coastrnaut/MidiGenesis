# Implementation Plan: Op family D Python test converted (MG-1083c1)

**Branch**: `round8/mg-1083bcd-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

tests/r6/r7/op_check.py (four CTests evidence.r7_op_plan, _transcript, _replay, _new_experiment) becomes the C++
program `r7_op_harness` (runner mg_core_tests, source tests/r6/r7/op_harness.cpp) with the same four cases, the same
argument contract (`--case --evidence [--bin] --work`), the same oracle (the pre-MG-963 studio.py of the
evidence.r7_oracle_runner export, launched from a re-pointed copy as a Python subprocess) and the same subject
(`mg_evidence op`). The planted runner root is built in C++ as plant.py --write-root builds it (fixture registry with
Index hashes, claim-table rules, validated methods, fixture analyses, fixture manifest, song, then `freeze.py --write`).
Each old check gets an assertion id OP-nnn printed on failure as `FAIL OP-nnn ...`. Proof: an evidence mutation
runner runs old and new against the unmutated export and against export copies with one planted change each; all
verdicts must agree before op_check.py is deleted. Census, family D map, slice plan and MG-965 reconciliation updated.

## Technical Context

**Language/Version**: C++20 (test program), CMake 3.25+
**Primary Dependencies**: tests/harness (mg_test_harness: subprocess, files incl. sha256, test-only JSON + canonical);
no product library
**Subjects (subprocesses)**: `mg_evidence op` (new side); oracle studio.py of the export through the Python
interpreter (old side); freeze.py (planting, retained); the studio hosts started by both tools
**Testing**: the four CTests; targeted runs through the test token; mutation runs on oracle copies
**Target Platform**: Windows x64 (record), Linux/macOS dev; path handling through std::filesystem only
**Constraints**: offline; work folders in the build tree; no holdout path; no Python test code inside the C++ program
(the oracle launcher is the oracle itself, re-pointed by two literal line replacements exactly as before)
**Scale/Scope**: 4 tests, about 45 old checks, about 120 tool calls per case

## Constitution Check

- I Native toolchains: C++/CMake test, the Python test removed; the only Python run is the oracle export (historical
  side of an equivalence test) and freeze.py (retained) - PASS.
- II Offline/deterministic: fixed clock and seed arguments as before; planted inputs - PASS.
- V Test-first, evidence-backed: assertion map, side-by-side and mutation logs before deletion - PASS.
- VI Honest quality: expected values hand-written or the oracle's outputs; no check silently dropped - PASS.
- VII Provenance: no frozen record, registration, deviation or pinned file touched - PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
tests/r6/r7/op_harness.cpp                      # new: cases plan, transcript, replay, new-experiment
tests/evidence/CMakeLists.txt                   # mg_r7_converted_test(r7_op_harness); the four add_test commands
                                                # run mg_core_tests r7_op_harness (names, labels, timeouts, env kept)
tests/r6/r7/op_check.py                         # deleted after the proof
tests/governance/r8/python_census.tsv           # op_check.py row removed
tests/governance/r8/family_d.tsv                # op_check.py row removed
tests/governance/r8/family_d_slices.tsv         # MG-1083c1 row removed, completion comment
tests/governance/r8/mg965_reconciliation.tsv    # consumers equal the tree (if op_check.py is named)
specs/1083c1-.../evidence/                      # assertion map, old/new runs, mutation runner + log, root compare
```

**Registration conditions** (unchanged): plan, transcript and replay only when Python, midigenesis_ws and
midigenesis_studio_core exist (Qt hosts); new-experiment when Python exists. The program is defined once, outside
those conditions' bodies, so both blocks can use it.

**Structure Decision**: a new program instead of more cases in r6_runner_harness: the op tests are evidence tests
with their own argument contract and oracle; the plant.py port needed is the default root only (about 30 lines,
documented as the port of plant.py `Planted()` with no options).

## Complexity Tracking

None.
