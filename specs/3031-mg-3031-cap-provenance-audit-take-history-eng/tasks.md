# Tasks: Take history of a factory song (MG-3031)

**Input**: specs/3031-mg-3031-cap-provenance-audit-take-history-eng/ (plan, research, data-model, contracts/factory-takes.md)
**Tests**: requested (FR-007: `backlog.mg3031.ac01_attempt_take_links`).

## Phase 1: Setup

- [X] T001 Register program `mg3031_take_history` (mg_core_tests, tests/core_standalone/mg3031_take_history.cpp, link mg_core) and test `backlog.mg3031.ac01_attempt_take_links` (PASS_REGULAR_EXPRESSION "mg3031_take_history ac01: OK") in tests/core/CMakeLists.txt; add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T002 Create include/midigenesis/orchestration/factory_takes.h with `kTakesSchema` "mg.factory.takes/1", `TakeEntry` (attempt >= 1, kind, state, optional path/sha256, optional reason, details), `TakeHistory` (attempts, clean, toJson) and `takeHistory(songDir)` per contracts/factory-takes.md; invariant "exactly one of take / reason is set"

## Phase 3: User Story 1 - every attempt's take or reason (P1)

**Goal**: FR-001..FR-005, FR-008. **Independent Test**: ac01 parts 1-3 (built, not built, not posted).

- [X] T003 [US1] Implement src/orchestration/factory_takes.cpp: list `attempt-<positive>` folders ascending (ignore others); no post.json -> `factory.take.not_posted`; unparseable post.json -> `factory.take.unreadable`; `built` false -> `factory.take.not_built` with the post `reasons` codes; built -> link `attempt-N/song.mid` with sha256 when it equals `outputs.midi`, plus held reason codes in details; path not a folder -> `factory.io`; read only
- [X] T004 [US1] Test parts 1-3 and the empty-folder and stray-folder cases in tests/core_standalone/mg3031_take_history.cpp over a planted folder in the scratch work dir; assert every entry has exactly one of link or reason and every file is byte-identical after reading

## Phase 4: User Story 2 - damaged takes reported (P2)

**Goal**: FR-004, FR-006 clean flag. **Independent Test**: ac01 part 4.

- [X] T005 [US2] In src/orchestration/factory_takes.cpp: built with song.mid absent -> `factory.take.missing`; bytes hash differs from `outputs.midi` -> `factory.take.differs`; missing/differs/unreadable set clean = false
- [X] T006 [US2] Test part 4 in tests/core_standalone/mg3031_take_history.cpp: removed take and changed byte give the two codes, clean false

## Phase 5: CLI and polish

- [X] T007 Add verb `takes` to src/cli/factory_post_cli.cpp: `factory takes SONG [--json]`, text lines per contract, exit 0 clean / 5 not clean (stderr first problem) / 2 usage / 3 I/O; update the factory usage text and docs/cli/README.md
- [X] T008 Regenerate catalogues (cmake/regen_generated.cmake) and the interface index; check prints 0 defects
- [X] T009 Build mg_core_tests and midigenesis; run `^backlog\.mg3031\.`, `^cli\.factory_`
- [X] T010 Planted fault: an entry left with neither link nor reason (not-posted branch sets no reason); ac01 fails; record it here; record the runner-side split

## Dependencies

T001, T002 -> T003 -> T004; T005 -> T006; T007 after T003/T005; T008 after T007; T009-T010 last.

## Parallel opportunities

T004 and T006 test cases can be written beside T003/T005 (same file, so in sequence by one person).

## Implementation strategy

MVP is US1; US2 guards link integrity; the CLI exposes both.

## Implementation notes (2026-12-22)

- T008: cmake/regen_generated.cmake (BUILD=OFF) regenerated the audit and the interface index: rows `cli factory takes`
  and `schema mg.factory.takes/1`, both owned by MG-3031; check prints 0 defects. The audit needed the coverage row
  `midigenesis factory takes: legacy:legacy_file` (tests/cli/studio/audit/coverage-map.json) and the verb in the
  top-level help line (src/cli/main.cpp). The spec names only its own command as a code span, so the owners of
  factory post and factory state are unchanged.
- T009: `^backlog\.mg3031\.` and `^cli\.factory_` pass (23 tests with the other two features).
- T010: planted fault (the not-posted branch sets no reason) fails ac01 at `oneOf(a[i])`; the tree was restored and
  rebuilt. Analysis E1: the CLI exit codes are covered by review, the usage text and the interface index row.
- Split (follow-up id): runner-side classification of dispatch refusals, cutoffs, timeouts and exhausted repairs, which
  live outside the song folder.
