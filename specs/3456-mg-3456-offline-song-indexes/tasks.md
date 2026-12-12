# Tasks: Offline song indexes in the results repository

**Input**: design documents in `specs/3456-mg-3456-offline-song-indexes/`
**Tests**: requested (constitution V); the planted test comes first. Cases T1..T9 are in `contracts/song-index.md`.

## Phase 1: Setup

- [X] T001 Search `tools/`, `src/cli*`, `scripts/experiments/` and `cmake/` for an existing index writer and record the result in `research.md`

## Phase 2: Foundational

- [X] T002 Write `tests/cmake/song_index_test.cmake` (cases T1..T9) and see it fail without the script
- [X] T003 Register `build.song_index` in `tests/build.cmake`

## Phase 3: User Story 1 - Write the missing indexes (P1)

**Goal**: one index per listed entry. **Independent test**: cases T1, T2, T3, T6, T7, T8, T9.

- [X] T004 [US1] Write mode in `cmake/song_index.cmake` (FR-001..FR-006, FR-008): path unique and byte-sorted, forward slashes, no comma, quote, semicolon, bracket or backslash; sha256 of 64 lowercase hex digits; bytes a whole number

## Phase 4: User Story 2 - Check an index later (P2)

**Goal**: changed, missing and unlisted songs are found. **Independent test**: cases T4 and T5.

- [X] T005 [US2] Check mode in `cmake/song_index.cmake` (FR-007)

## Phase 5: Real run and cross-checks

- [X] T006 Write the 12 real indexes to the staging folder with `cmake/song_index.cmake`, outside a quiet window; count files and rows (SC-001)
- [ ] T007 Write again and compare the 12 files byte for byte; run the check mode (SC-002)
- [ ] T008 Recompute every sha256 with a second tool and compare the path sets (SC-003); compare `git status` of the results repository before and after (SC-004)
- [ ] T009 Index the stored E02 songs into staging and compare them with the partial stored index (Clarifications)
- [ ] T010 Run the governance and docs checks that need no build; search the branch for user home paths

## Dependencies

T001, then T002 and T003, then T004, T005, then T006..T010 in order. The stories share one script, so nothing runs in parallel.

## Implementation strategy

T001..T004 and T006 already give the missing indexes (first usable result); T005 adds the later check.
