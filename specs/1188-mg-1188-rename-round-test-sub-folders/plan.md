# Implementation Plan: Rename round test sub-folders

**Branch**: `round8/specs` (spec folder `specs/1188-mg-1188-rename-round-test-sub-folders`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1188-mg-1188-rename-round-test-sub-folders/spec.md`

## Summary

Move the five round sub-folders (130 files) with `git mv` to purpose-named folders (research.md R1), repoint the 71
live readers, append one row per moved file to `docs/lab/history-words/engineering-path-map.tsv`, and lower the
`tests` ratchet. No CTest name, label or count changes. The top-level `tests/r6`, `tests/r7`, `tests/r8` folders are
MG-1033's; this feature only confirms with `governance.no_round_wording` that none remain once MG-1033 lands.

## Technical Context

**Language/Version**: CMake scripts, test data files, and the C++ sources that name the folders (path strings only)

**Primary Dependencies**: MG-1184/1185 (inventory, check, ratchet); MG-1186 (path map file); MG-1033 (top-level folders)

**Storage**: `docs/lab/history-words/engineering-path-map.tsv` (append-only)

**Testing**: `ctest -N` before/after, the suites registered from the five folders, `governance.no_round_wording`, `mg_ledger validate` and `registration-unchanged`

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: repository rename

**Constraints**: records (39 in docs/lab and .autonomy) untouched; pinned files stay (none found, research R2); same test names

**Scale/Scope**: 130 files, 5 folders, 71 live readers

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II Deterministic | PASS | identical test list; expected-output fixtures that print paths change only by the map |
| V Test-first evidence | PASS | before/after `ctest -N` and the moved suites run |
| VII Provenance | PASS | append-only map; records and pins untouched |

## Project Structure

```text
specs/1188-mg-1188-rename-round-test-sub-folders/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/folder-map.md
└── tasks.md

tests/governance/gate_workflow/     (was tests/governance/r6/gate_workflow)
tests/governance/portability/       (was tests/governance/r7)
tests/governance/repo_structure/    (was tests/governance/r8)
tests/ledger_cpp/planning/          (was tests/ledger_cpp/r8)
tests/journeys/                     (was tests/journeys/r6, flattened: it is the only folder there)
docs/lab/history-words/engineering-path-map.tsv
```

**Structure Decision**: one purpose folder per old folder, keeping inner layout, so every reader changes by a single
prefix replacement.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/folder-map.md](contracts/folder-map.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
