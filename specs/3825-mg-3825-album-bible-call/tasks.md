# Tasks: Album bible call

**Input**: Design documents from `specs/3825-mg-3825-album-bible-call/`

**Tests**: the ledger names one test, `backlog.r8_326.ac02`; both planted faults are run against it.

## Phase 1: Setup

- [ ] T001 Add the option `--approval` in src/cli/studio/studio_core.cpp and declare the new command file in src/cli/studio/studio_core.h and src/cli/studio/studio_commands.cpp

## Phase 2: Foundational

- [ ] T002 Request text (title, concept, bible and the person's request only) and approval code (kind, receiver, request, album token, number of opinions) in include/midigenesis/workspace/album_bible_call.h and src/workspace/album_bible_call.cpp (FR-001, FR-002, FR-010)

## Phase 3: User Story 1 - Ask a model for the album bible (P1)

**Goal**: announce, approve, one call, one new album revision.

**Independent Test**: a mock script with a good bible.

- [ ] T003 [US1] Reply rule for a bible, one object with the single field `bible`, checked by the album's own reader on a copy of the album, in src/workspace/album_bible_call.cpp (FR-005)
- [ ] T004 [US1] Command `album bible`: announcement, code check, one call through the existing pipeline, new revision, in src/cli/studio/studio_album_bible.cpp (FR-001 to FR-005, FR-009)
- [ ] T005 [US1] Test of announcement, approval, wrong code, used code, unchanged bible and text content in tests/cli/studio/reports/album_bible_call_check.cpp, registered in tests/cli/studio/reports/reports.cmake (SC-001, SC-005)

## Phase 4: User Story 2 - A bad reply costs nothing but the call (P1)

**Goal**: the album has the same revisions after every way to fail.

**Independent Test**: one mock script per way to fail.

- [ ] T006 [US2] Reasons for refused, failed, cancelled and invalid replies with the run manifest, in src/cli/studio/studio_album_bible.cpp (FR-003, FR-006)
- [ ] T007 [US2] Test of refusal, cancellation, timeout, unreadable text, extra field, broken bible and a missing stated motif in tests/cli/studio/reports/album_bible_call_check.cpp (SC-002)

## Phase 5: User Story 3 - Hear a second opinion (P2)

**Goal**: an opinion beside the bible that changes nothing.

**Independent Test**: store an opinion whose text holds another bible.

- [ ] T008 [US3] Opinion reply (`opinion`, 1 to 6000 bytes of valid UTF-8, no other field), event `album.opinion` and its reader in src/workspace/album_bible_call.cpp (FR-007, FR-008)
- [ ] T009 [US3] Command `album opinion`, with and without a receiver, in src/cli/studio/studio_album_bible.cpp (FR-007, FR-008)
- [ ] T010 [US3] Test of stored opinions, their mark after a new bible, and the same album revisions in tests/cli/studio/reports/album_bible_call_check.cpp (SC-003)

## Phase 6: Polish

- [ ] T011 [P] Section in docs/cli/README.md, entries in tests/cli/studio/parity/parity-map.json, and the generated interface files
- [ ] T012 Run both planted faults (the opinion changes the bible; a refused reply changes the album) and record them in specs/3825-mg-3825-album-bible-call/evidence/planted.md (SC-004)

## Dependencies & Execution Order

T001 and T002 first. Story 1 before story 2 and 3, which are independent of each other. T011 and T012 last.

## Parallel Example

T011's documentation can be written beside T005, T007 and T010.

## Implementation Strategy

Stories 1 and 2 together are the smallest useful part; story 3 follows.
