# Implementation Plan: Dead-code removal and round-name renames of the repository checks (MG-1028)

**Branch**: `round8/mg-1028-1030-split` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1028-mg-1028-dead-code-removal-round-name/spec.md`

## Summary

Implementation starts only after the lead merges G6 (MG-1023..MG-1026, `round8/mg-1023-1027-errors-helpers`) into
this branch and names the commit. Steps, each its own commit:

1. Baseline (before any change): build `mg_repo_check` at the merged base, save `mg_repo_check list` as
   `tests/governance/r8/repo_check_subcommands.txt` (sorted names only) and the self-test case counts
   (`mg_repo_check self-test` summary) into the evidence folder; save `ninja -t commands` of the agent build.
2. New checks first (test-first, research R4): `tests/governance/r8/round_names.cmake` (name inventory) and
   `tests/governance/r8/repo_check_list.cmake` (subcommand list), registered in the new group batch file
   `tests/repo_check/batches/r8-g7.cmake`. Before step 3 the name inventory fails on the 14 files (expected red) and
   the list check passes.
3. Pure moves: `git mv` of the 14 files to the names in [data-model.md](data-model.md) (no content change in the move
   commit, so other branches' edits follow the rename).
4. Identifier renames: the six round-labelled namespaces and the eight registration identifiers, with every use in
   `tools/repo_check` (about 700 qualified uses in 22 files, mechanical), the `#include` lines and the
   `tools/repo_check/CMakeLists.txt` comment that names `checks/round6_migration.cpp` (S1, comment only).
5. Header comments of the 14 files rewritten to say what the file checks or provides (FR-003).
6. Dead-code audit (research R2, R3): candidate list from the G6 forwards and duplicates plus unused functions in the
   renamed files; one caller-map row per candidate; deletions with callers moved to the successor in the same commit.
7. Evidence: `name-map.tsv`, `caller-map.tsv`, the search command outputs, before/after `ninja -t commands` (only
   `mg_repo_check` objects and link change; no product command changes), targeted test logs.

## Technical Context

**Language/Version**: C++20 (checker sources), CMake 3.25+ script mode for the two new checks
**Primary Dependencies**: mg_repo_check, mg_core (Qt-free; JSON, hash, text and path helpers from G6)
**Storage**: evidence files in the feature folder; check work folders under the build tree
**Testing**: CTest; targeted runs through the build and test tokens (below-normal, -j 8, ctest -j 4 --timeout 900)
**Target Platform**: Windows x64 of record; the scripts are portable (Linux/macOS CI run the same batch)
**Project Type**: repository tooling (no product change)
**Performance Goals**: none (no timing part in AC02/AC04)
**Constraints**: stable public ids unchanged (FR-004); no edits under `.autonomy/`, historical `specs/`, `docs/lab/`
history, `tools/ledger`, `src/`, `include/`, earlier batch and parity files (FR-013); never read `out/r6-evidence`,
`out/r6-holdout`, the freeze worktree or the bin-root; every search prunes `out/`
**Scale/Scope**: 14 file renames, 6 namespaces, 8 registration identifiers, about 10 dead-code candidates, 2 new checks
**Unknowns**: none (research.md R1-R6)

## Constitution Check

- I Native toolchains: tooling only; product binaries untouched (proved by `ninja -t commands`). PASS
- II Local-first, deterministic core: no network, no product code. PASS
- III Modular engines: checker stays one program with self-registering subcommands; no shared list edited. PASS
- IV MIDI correctness: not affected. PASS
- V Test-first: both new checks are added and run red/green before the renames; every deletion is guarded by the
  build and the self-tests. PASS
- VI Honest quality: a kept candidate is reported with its caller, never silently dropped; SKIPPED is never a pass. PASS
- VII Provenance: historical records untouched; the name map links old and new paths; MIT license untouched. PASS

Post-design re-check: PASS (no new dependency, no product change).

## Project Structure

### Documentation (this feature)

```text
specs/1028-mg-1028-dead-code-removal-round-name/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analyze.md
├── contracts/checks.md
└── evidence/ (name-map.tsv, caller-map.tsv, searches/, commands-before.txt, commands-after.txt, test logs)
```

### Source Code (repository root)

```text
tools/repo_check/checks/   14 renamed files; namespace users updated; forwards removed per caller map
tools/repo_check/helpers/  forwards removed per caller map (only where G6 left them)
tools/repo_check/CMakeLists.txt   comment naming the migration audit file (S1)
tests/governance/r8/round_names.cmake, repo_check_list.cmake, repo_check_subcommands.txt   (new, S1)
tests/repo_check/batches/r8-g7.cmake   (new group batch file; globbed, no shared list edited)
```

**Structure Decision**: tooling-only change inside `tools/repo_check` plus two new CMake checks in the S1 folder.

## Complexity Tracking

None.
