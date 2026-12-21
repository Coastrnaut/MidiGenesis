# Tasks: Engine limits in two contexts, and a filled section with a named substitution

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/catalog-limits.md](contracts/catalog-limits.md)

## Phase 1: User Story 1 (P1), limits that also hold inside a song

**Goal**: two measurements with provenance for every engine. **Independent test**: `core.engine_limits_contexts`.

- [x] T001 [US1] Write case `contexts` in `tests/core_standalone/engine_limits_contexts_check.cpp` and register `core.engine_limits_contexts` in `tests/core/CMakeLists.txt`: the first situation equals `measureEngineLimits` of before, the second starts at bar 9 in C major, at least one engine differs, each limit is tight (one step below fails, or the limit is the smallest value), the provenance line is built from the input, planted copy of the first situation is caught (FR-001, FR-002, FR-004, SC-001, SC-003)
- [x] T002 [US1] The two situations and the provenance text in `include/midigenesis/generators/engine_limits.h` and `src/generators/engine_limits.cpp` (FR-001, FR-002, FR-006)
- [x] T003 [US1] The two lines of the contract in `src/cli/main.cpp`; the regular expression of `cli.catalog_describe_limits` in `tests/cli/CMakeLists.txt` gains them (FR-003, FR-004)
- [x] T004 [US1] The page in `tests/tools/catalog_tool.cpp`; renew `tests/resources/generated/reference/catalog/engine-limits.md` (FR-003)

## Phase 2: User Story 2 (P1), the section is filled and the change is named

**Goal**: notes in the section and one warning. **Independent test**: `core.engine_substitution_filled`.

- [x] T005 [US2] Case `filled` in `tests/core_standalone/engine_limits_contexts_check.cpp`, registered as `core.engine_substitution_filled`: for each engine of finding 3 of the cookbook a short section and a narrow register; notes inside the section and the register, one warning with section, track, requested and playing engine, no warning where the engine can play, planted announced but empty section is caught (FR-005, SC-002, SC-003)

## Phase 3: Documentation and proof

- [x] T006 "Engine limits" in `docs/guides/engines.md` and the text after the example in `docs/README.md` (FR-001)
- [x] T007 Build and run the tests of `quickstart.md`, the CLI suite and `governance.interface_index`; record results here (SC-004)

## Dependencies

T002 before T001 can build, T003 and T004. T005 needs only T002's file. T006 after T003. T007 last, with a build token. No task is parallel within one file.

## Implementation strategy

User Story 1 is the smallest useful part. User Story 2 is proof for behaviour that MG-636 delivered; code changes there only if the proof fails.

Results 2026-12-21 on the merged branch: core.engine_limits_contexts (299 engines, 37 differ inside a song), core.engine_substitution_filled (9 short sections, 4 narrow registers), core.engine_robustness, catalog.engine_limits, cli.catalog_describe_limits passed; first-situation limits of all 299 engines unchanged on the renewed page.
