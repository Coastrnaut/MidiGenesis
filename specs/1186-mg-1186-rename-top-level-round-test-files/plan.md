# Implementation Plan: Rename the top-level round test files

**Branch**: `round8/specs` (spec folder `specs/1186-mg-1186-rename-top-level-round-test-files`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1186-mg-1186-rename-top-level-round-test-files/spec.md`

## Summary

Rename the 22 top-level `tests/round3_*..round5_*.cmake` and `tests/r6_*.cmake` files with `git mv` to purpose names
(table in research.md R1), repoint their 22 include lines (21 in tests/CMakeLists.txt, 1 in
tests/governance/CMakeLists.txt) and the comments that name them in tests/repo_check/batches/r6-273.cmake and
r6-282.cmake, reword the round markers in their comments, append 22 rows to the shared path map
`docs/lab/history-words/engineering-path-map.tsv`, and lower the `tests` ratchet. No CTest name or label changes.

## Technical Context

**Language/Version**: CMake 3.x scripts (no C++ change)

**Primary Dependencies**: MG-1184 inventory and MG-1185 check (counts and ratchet); MG-1033 capability names (purpose names follow them where one fits)

**Storage**: `docs/lab/history-words/engineering-path-map.tsv` (append-only, columns `old_path new_path feature`)

**Testing**: `ctest -N` name list before and after (identical), `governance.no_round_wording`, `mg_ledger validate`, `mg_ledger registration-unchanged`

**Target Platform**: Windows x64 of record; Linux and macOS CI use the same file set

**Project Type**: repository rename

**Performance Goals**: N/A

**Constraints**: test count and names unchanged; recorded, frozen and registration files untouched; docs/lab outside docs/lab/engineering is research's (RP-235), so its mentions stay for research

**Scale/Scope**: 22 file moves, 22 include lines, 2 batch-file comments, 1 live engineering doc line, 22 map rows

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II Deterministic | PASS | identical test list before and after |
| V Test-first evidence | PASS | `ctest -N` lists captured before the move |
| VII Provenance | PASS | old paths resolve through the append-only map; records untouched |

## Project Structure

```text
specs/1186-mg-1186-rename-top-level-round-test-files/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/path-map.md
└── tasks.md

tests/<22 purpose-named>.cmake
tests/CMakeLists.txt, tests/governance/CMakeLists.txt
tests/repo_check/batches/r6-273.cmake, r6-282.cmake (comments only)
docs/lab/history-words/engineering-path-map.tsv
docs/lab/history-words/engineering-ratchet.tsv (tests row lowered)
```

**Structure Decision**: files stay in `tests/` (spec FR-007).

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/path-map.md](contracts/path-map.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
