# Implementation Plan: Disposable candidate checks (MG-1052)

**Branch**: `round8/mg-1036-1052-select-release` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

A CMake driver (`cmake/disposable_candidate.cmake`) clones the candidate commit into a work folder, removes docs/,
hides Python (filtered PATH, Python packages disabled for configure), configures, builds and runs the gate tier (or
an operator regex), writes a trace (`mg.candidate_trace/1`) and asks a new Qt-free `mg_repo_check candidate-checks`
subcommand for the status; given an evidence folder and a HEAD candidate it binds the trace through MG-1051's
`cmake/release_candidate.cmake`. The subcommand has three modes: `trace` (AC02), `mutation` (AC04: critical groups vs
MG-1009's `coverage-mutation.tsv`) and `performance` (AC06: MG-1009 `summary.tsv` vs targets, baseline vs candidate
test listings with a retired list), plus `--validate-data` for the three tracked data files under tools/release/.
The typed checklist gains kinds candidate_run, mutation_map and performance.

## Technical Context

**Language/Version**: C++20 (mg_repo_check), CMake 3.25+ script
**Primary Dependencies**: git (clone, checkout, rev-parse, status), CMake/CTest of the operator, MG-1009 outputs
**Storage**: tracked data tools/release/{critical_mutations,performance_targets,retired_tests}.tsv; traces and
reports in the caller's work folder
**Testing**: `governance.r8_candidate_checks_selftest`, `governance.r8_candidate_checks_data`,
`governance.r8_disposable_candidate` (planted git project, LANGUAGES NONE, three commits: clean, docs read, Python
needed)
**Target Platform**: Windows x64 of record; Linux/macOS path separators handled
**Performance Goals**: none; no timing taken
**Constraints**: no process start in mg_repo_check; the source checkout unchanged; disposable folder outside it;
no docs read as a step; MG-1007/1008/1009 and MG-571 unchanged
**Scale/Scope**: one candidate per run; tens of groups/targets

## Constitution Check

- I Native toolchains: C++/CMake only; the feature proves the build needs no Python. PASS
- II Local-first: git clone from the local checkout, no network. PASS
- V Test-first: three checks registered and failing first. PASS
- VI Honest quality: empty lists and unmeasured targets are `not_run`; misses listed; the py-launcher limit disclosed in
  the trace. PASS
- VII Provenance: the trace names the candidate commit; bound with digests through MG-1051. PASS
Post-design: unchanged, PASS.

## Project Structure

```text
cmake/disposable_candidate.cmake                   # new driver
tools/repo_check/checks/candidate_checks.cpp       # new subcommand
tools/release/critical_mutations.tsv               # new, header only (F24 adds rows)
tools/release/performance_targets.tsv              # new, header only (F28 adds rows)
tools/release/retired_tests.tsv                    # new, header only
tools/release/checklist.json                       # + kinds candidate_run, mutation_map, performance
tests/repo_check/batches/r8-g11.cmake              # + three tests
tests/repo_check/parity/r8-g11.json                # + candidate-checks
tests/governance/r8/disposable_candidate.cmake     # new planted fixture
```

## Complexity Tracking

None.
