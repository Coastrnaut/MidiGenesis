# Implementation Plan: Disposition table for every governance check (MG-1004)

**Branch**: `round8/mg-1000-1004-governance` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1004-mg-1004-disposition-table-every-governance-check/spec.md`

## Summary

Write `tests/governance/dispositions.json` (schema `mg.r8.dispositions/1`), one row per registered `governance.*`
CTest test, and check it with a new `mg_repo_check dispositions` subcommand against the build's CTest json-v1 test
list. Prove two kept invariants with planted negatives: oracle isolation (R8F03-AC05) by configuring a disposable
project with the repository's oracle helper and running the existing independence check, and test honesty
(R8F03-AC06) by planted runners checked by a new `mg_repo_check run-honesty` subcommand. No check is retired.

## Technical Context

**Language/Version**: C++20 (mg_repo_check), CMake 3.28 script mode for drivers
**Primary Dependencies**: mg_repo_check's existing framework (`MG_REPO_CHECK`, `Context`, `Cases`, `TempTree`,
`readJson` returning `mg::Json`); cmake/MidiGenesisOracles.cmake and cmake/OracleIndependence.cmake (existing)
**Storage**: JSON data file in the repository; logs and failure records in the build tree
**Testing**: CTest (`governance.r8_*`), self-tests inside mg_repo_check, CMake script drivers
**Target Platform**: Windows x64 (runs of record); Linux/macOS dev builds run the same portable code
**Project Type**: repository tooling (CLI checks and CTest drivers)
**Performance Goals**: none beyond the CTest timeouts (600 s per driver); no timing measurements
**Constraints**: read-only on the repository; no network, out/, holdout or credential access; no process start inside
mg_repo_check (drivers start processes); C++/CMake only (no Python)
**Scale/Scope**: 318 governance tests today; 5 new CTest tests

## Constitution Check

- Principle I (platforms): portable standard C++ and CMake; no `_WIN32` branches needed. PASS
- Qt-free core: no change to src/; mg_repo_check does not link Qt. PASS
- Tooling in C++/CMake (CLAUDE.md, Round 8 all C++): no Python. PASS
- Offline default and privacy: no network, provider, credential or holdout path. PASS
- Test honesty (MG-835 rules): every new pass-pattern test gets a reviewed reason in
  tests/r6/end_user_paths/honesty-reasons.json; every new repo_check registration gets a parity record. PASS
- Preserve evidence: no check is retired or weakened; dispositions are records (FR-009). PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1004-mg-1004-disposition-table-every-governance-check/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/dispositions.cpp   # new: `dispositions` and `run-honesty` subcommands + self-tests
tests/governance/dispositions.json         # new: the disposition table
tests/governance/r8/dispositions_list.cmake  # new: produces the json-v1 list (MG-1005 contract), runs the check
tests/governance/r8/oracle_isolation.cmake   # new: disposable configure + OracleIndependence on planted lists
tests/governance/r8/oracle_project/          # new: tiny CMake project with planted oracle targets
tests/governance/r8/run_honesty.cmake        # new: planted runners + run-honesty validator
tests/governance/r8/honesty_runners/         # new: planted runner scripts
tests/governance/CMakeLists.txt            # S11: registration of the five tests (MG-1004 first)
tests/repo_check/parity/r8-g1.json         # parity records for the two new subcommands
tests/r6/end_user_paths/honesty-reasons.json # honesty reasons for the new drivers
```

**Structure Decision**: one new check source holding both subcommands (they share the rule set of the honesty
convention and the JSON helpers); drivers under tests/governance/r8 beside the other G1 drivers.

## Complexity Tracking

None. The table is large (318 rows) but flat data; it is written once by the agent from the registered tests and the
registration comments, then reviewed and edited as data.
