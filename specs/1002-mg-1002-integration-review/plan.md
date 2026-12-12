# Implementation Plan: Integration review (MG-1002)

**Branch**: `round8/mg-1000-1004-governance` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

A read-only `cmake -P` review script, `cmake/integration_review.cmake`, compares a candidate branch with its base under
a JSON review file: files outside the allowed paths (AC05), drift since a pin and whether the base is merged (AC01),
restricted-history ancestors and unauthorized or missing cherry-picks (AC03). It runs only read-only git commands. Three
CTest drivers under `tests/governance/r8/` build disposable repositories in the build tree. AC02, AC04 and AC06 are a
runbook draft for the lead.

## Technical Context

**Language/Version**: CMake 3.28 script language (`cmake -P`), git CLI (read-only subcommands)
**Primary Dependencies**: git (rev-parse, merge-base, rev-list, diff --name-status, log --format, cherry), CMake string(JSON)
**Storage**: none; the review file is JSON read with string(JSON)
**Testing**: CTest drivers (cmake -P) creating disposable repositories under `${CMAKE_BINARY_DIR}`
**Target Platform**: Windows x64 (record), Linux and macOS (portable CMake; no shell)
**Project Type**: repository tooling (governance)
**Performance Goals**: none beyond the CTest timeout (each driver well under 120 s on small fixtures)
**Constraints**: never updates refs, pushes, fetches, deletes or writes the work tree or objects of the reviewed repo;
no network; no Python; disposable repos set a local identity only
**Scale/Scope**: one candidate per run; fixtures of under 20 commits

## Constitution Check

- I Native toolchains: CMake script and git, portable to all three platforms. PASS
- II Local-first, offline: local git only, no fetch or network. PASS
- III Modular: new script and a new test folder; the registration goes in the group's globbed batch file
  (tests/repo_check/batches/r8-g1.cmake), not in tests/governance/CMakeLists.txt (S11 is MG-1004's first). PASS
- IV MIDI correctness: not touched. PASS
- V Test-first: drivers and planted adverse cases written before the review logic (tasks order). PASS
- VI Honest quality: informational findings never turn a blocked review into OK; no force or deletion. PASS
- VII Provenance and licence: the authorized map carries a note per commit; no third-party content. PASS
- Post-design re-check (after research and contracts): unchanged, all PASS.

## Project Structure

```text
cmake/integration_review.cmake                     # new: the review (cmake -P)
tests/governance/r8/integration_common.cmake       # new: disposable repo helpers, ref snapshot before/after
tests/governance/r8/integration_allowed_paths.cmake  # new: AC05
tests/governance/r8/integration_ref_drift.cmake      # new: AC01
tests/governance/r8/integration_cherry_picks.cmake   # new: AC03
tests/repo_check/batches/r8-g1.cmake               # registrations of the three tests (group batch file)
specs/1002-mg-1002-integration-review/runbook-draft.md  # AC02/AC04/AC06 for the lead
```

**Structure Decision**: the plan entry names `cmake/integration_review.cmake` and `tests/governance/r8/integration_*`;
`tests/governance/r8/` exists from MG-1000 (S1).

## Complexity Tracking

None.
