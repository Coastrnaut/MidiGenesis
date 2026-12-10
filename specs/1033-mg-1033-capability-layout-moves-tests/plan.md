# Implementation Plan: Capability layout moves of tests (MG-1033)

**Branch**: `round8/mg-1033-1035-testlayout` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1033-mg-1033-capability-layout-moves-tests/spec.md`

## Summary

Reuse the MG-1029 move method for test folders. Steps, each its own commit:

1. Baseline before any move: agent Release build of the slot (predecessors MG-1004, MG-1007, MG-1029/1030 merged);
   `ctest --preset agent-ninja-release -N` and `--show-only=json-v1` saved to `evidence/ctest-before.*`; the moved
   tests (by name, research R3) run through the test token and saved as `evidence/run-before.txt`.
2. Blocker search (R1): for every folder under `tests/r6` and `tests/r7`, search the tracked active tree for records
   that pin it (pins manifest, disposition table, MG-1029 allow list, recorded-archives list, registration paths in
   `tools/ledger/repath.cpp`, research-owned checked guides under `docs/lab/reference/`); write `evidence/census.tsv`
   (one disposition per folder).
3. Check first: `tests/governance/r8/test_paths.cmake` with the move map `tests/governance/r8/test-moves.tsv`
   (contract in [contracts/checks.md](contracts/checks.md)); self-test with planted cases; registered as
   `governance.r8_test_paths` and `governance.r8_test_paths_selftest` in a new batch file
   `tests/repo_check/batches/r8-g8.cmake` included next to `r8-g7.cmake`. Map rows start empty (check passes).
4. Moves (pure `git mv` commit) per the move map in [data-model.md](data-model.md).
5. Consumers: every active reference (R2) updated; the map rows added; catalog taxonomy rows (R4) added; the Linux
   dev-only tool's prefix is not affected (linux_qt does not move).
6. Reconfigure, build, `ctest -N` after; compare name lists (equal) and moved tests' properties (equal except the
   moved file's own path); run the moved tests after; planted mutant in one moved test (R5) caught; record evidence.

## Technical Context

**Language/Version**: CMake 3.25+ (`-P` check, registration lists), C++20 test sources moved unchanged
**Primary Dependencies**: CMake, Ninja, MSVC; mg_repo_check capability-catalog (MG-1007)
**Storage**: evidence in `specs/1033-mg-1033-capability-layout-moves-tests/evidence/`
**Testing**: CTest targeted runs through the test token; before/after lists
**Target Platform**: Windows x64 of record; lists portable (Linux/macOS CI build the same lists)
**Project Type**: native C++ application, test-layout refactor
**Performance Goals**: none (no timing claim)
**Constraints**: test names unchanged; no edit of `src/`, `docs/`, `specs/` (other than this folder), ledger,
`out/`, `.autonomy/evidence`, pins manifest, recorded archives; walks prune `.git`, `.claude`, `build`,
`node_modules`, root `out`, `r6-holdout*`
**Scale/Scope**: 13 folders (6 Round 7, 7 Round 6), about 50 files, about 25 consumer lines, 2 new tests
**Unknowns**: none (research.md R1-R6)

## Constitution Check

- I Native toolchains: CMake/C++ only; no Python added. PASS
- II Offline deterministic core: no product change; mg_core untouched. PASS
- V Test-first, evidence-backed: check and self-test before the moves; before/after lists and runs as evidence. PASS
- VI Honest quality: names and results compared, not assumed; blockers listed, not hidden. PASS
- VII Provenance: history and pinned records untouched; moves keep Git history (`git mv`). PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/1033-mg-1033-capability-layout-moves-tests/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/checks.md
└── evidence/ (census.tsv, move-map.tsv copy, ctest-before/after, run-before/after, negatives.txt, catalog-diff.txt)

tests/governance/r8/test_paths.cmake        (new check)
tests/governance/r8/test-moves.tsv          (new move map)
tests/repo_check/batches/r8-g8.cmake        (new registration)
tests/cli/studio/{analyze_outputs,corpus,lab,plan,smf}/  tests/theory/fixtures/
tests/album/checks/  tests/ai/{audit,budget,multikey}/  tests/orchestration/recheck/
tests/workspace/{revision,semantic_merge}/
```

**Structure Decision**: whole folders move under existing capability roots (`tests/cli/studio`, `tests/orchestration`,
`tests/workspace`) or new ones (`tests/theory`, `tests/album`, `tests/ai`); registration stays in the file that
registers today (only paths change), so the test-list files (S7) change minimally.

## Complexity Tracking

None.
