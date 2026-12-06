# Tasks: Claims-code alignment: usage text and header comment (MG-755, R6-248)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/claims-text.md](contracts/claims-text.md)
**Tests**: required (test-first); named tests `cli.r6_ws_album_usage_verbs`, `core.r6_metric_catalog_comment`.

## Phase 1: Setup

- [X] T001 Create tests/r6/claims_code/ and register both tests (tests/cli/CMakeLists.txt inside `if(TARGET midigenesis_ws)` with the Qt bin PATH environment; tests/core/CMakeLists.txt for every preset), each with PASS_REGULAR_EXPRESSION `<program>: OK`

## Phase 2: Foundational

(none: both stories are independent)

## Phase 3: User Story 1 - top-level usage lists every album verb (P1)

**Goal**: FR-001..FR-003. **Independent test**: `cli.r6_ws_album_usage_verbs`.

- [X] T002 [P] [US1] Write tests/r6/claims_code/ws_album_usage_verbs_check.cpp: run `midigenesis_ws` and `midigenesis_ws album`, parse both verb sets ("Must be non-empty"), compare, print both, run `album <verb> --help` per verb (exit 0), self-check the comparison on a doctored top-level line without `metrics` (must report `metrics` missing); confirm it FAILS on the current usage (red)
- [X] T003 [US1] Add `metrics` to the top-level album line in src/cli_ws/ws_cli.cpp (order as in albumUsage); test passes (green)

## Phase 4: User Story 2 - header comment states the catalogue size (P1)

**Goal**: FR-004, FR-005. **Independent test**: `core.r6_metric_catalog_comment`.

- [X] T004 [P] [US2] Write tests/r6/claims_code/metric_catalog_comment_check.cpp: read include/midigenesis/analysis/analysis.h, take the `//` comment of the `metricCatalog()` declaration, extract its only integer, require `metric registry`, compare with `metricCatalog().size()`; self-checks on doctored comments (wrong count, no number, no registry name) each fail; confirm it FAILS on `>= 30` (red)
- [X] T005 [US2] Rewrite the comment in include/midigenesis/analysis/analysis.h to state the exact count (39) and name the metric registry (`metricRegistry()`, metric_registry.h); test passes (green)

## Phase 5: Polish & cross-cutting

- [X] T006 Re-run `cmake --preset windows-msvc-ninja`, build agent-ninja-release (build token), test-count check `ctest --preset agent-ninja-release -N -R "^(cli\.r6_ws_album_usage_verbs|core\.r6_metric_catalog_comment)"` = 2, run both tests
- [x] T007 Write evidence under .autonomy/evidence/MG-755/ (command, exit code, log sha256, revision) for both test logs
- [x] T008 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), full Release ctest after the final main merge (group run), final report (P9)

## Dependencies

T001 -> T002, T004; T002 -> T003; T004 -> T005; T003, T005 -> T006 -> T007 -> T008. US1 and US2 are independent.

## Parallel example

T002 and T004 (different files).

## Implementation strategy

MVP = US1 (the user-visible usage text); US2 follows in the same build. Core-release build/tests are the lead gate's (CLAUDE.md B6).
