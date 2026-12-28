# Tasks: a song asked for in a compound metre plays at the asked speed

**Input**: Design documents from `/specs/4204-mg-4204-compound-metre-tempo-in-every-request/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/factory-tempo.md

**Tests**: asked for by the ledger: one for each acceptance criterion on the command line, each with a planted fault.

## Phase 1: Setup

- [X] T001 With a build from before this change, record the request hashes of fixed 4/4 and 3/4 briefs (funk harness sheet, industrial harness sheet, short create request) and one small pool with a 4/4, a 3/4 and a compound brief, for use in `tests/cli/factory_compound_tempo.cmake`

## Phase 2: Foundational (blocks every story)

- [X] T002 Add the tempo text version to `FactoryBrief` and the public compound-metre rule (den 8, numerator a multiple of 3 from 6 up) in `include/midigenesis/orchestration/factory_brief.h` and `src/orchestration/factory_brief.cpp`; the stored form has `tempo_text` only when it is 2 (FR-004, FR-006)
- [X] T003 Read `tempo_text` in `src/orchestration/factory_brief.cpp`: absent is 1; any stored value other than 2 is `factory.pool_range`; 2 on a metre that isn't compound is a range problem (FR-005, FR-007)

## Phase 3: User Story 1 - The request says which tempo number to write (P1)

**Goal**: every new request in a compound metre names the number.
**Independent test**: `factory brief --metre 12/8 --tempo 88`, then `factory prompt` with the funk harness sheet.

- [X] T004 [US1] Set version 2 for compound metres when a brief is built or a pool is imported in `src/orchestration/factory_brief.cpp` (FR-001)
- [X] T005 [US1] Write the longer tempo line in the brief text and use the one compound rule in `src/orchestration/factory_prompt.cpp` (FR-002, FR-003)
- [X] T006 [P] [US1] Extend `tests/core/test_factory_prompt.cpp` and `tests/core/test_factory_brief.cpp`: the line for 6/8, 9/8 and 12/8, the rounding of 101, equal numbers in both places of a fresh sheet, a built and an imported brief, and a pool of 200 funk briefs in which every compound request of both harness texts and of the short create request names its number (SC-001); planted: a version 1 brief has no number
- [X] T007 [US1] Write `tests/cli/factory_compound_tempo.cmake` part 1 and register `cli.factory_compound_tempo` in `tests/cli/CMakeLists.txt`: both harness sheets and the planned create request name 132 for a felt 88 (AC-1); planted: the same brief without the field gives today's request

## Phase 4: User Story 2 - Everything already made keeps its bytes (P1)

**Goal**: old pools and approved plans run on; other metres don't change.
**Independent test**: the recorded hashes and the old pool of T001.

- [X] T008 [US2] Keep the old text for the X1 re-assembly in `src/cli/factory_cli.cpp` (FR-013)
- [X] T009 [US2] Count the compound briefs with the old text in `src/orchestration/factory_brief.cpp` and print the note of `factory plan` in `src/cli/factory_batch_cli.cpp` (FR-008)
- [X] T010 [US2] `tests/cli/factory_compound_tempo.cmake` part 2: recorded hashes for 4/4 and 3/4 (AC-2); the old pool gives the old bytes and the old plan hash, its approved plan runs with the mock route, the pool made again has another plan hash and refuses the old approval (AC-4); X1 bytes; the note present for the old pool and absent for the new one; planted: a changed `tempo_text` and one on a 4/4 brief are refused

## Phase 5: User Story 3 - A song that still has the felt number gets a remark (P2)

**Goal**: the person who posts a slow song is told, and nothing else changes.
**Independent test**: post a 12/8 chart with TEMPO 88 beside its request.

- [X] T011 [US3] Read the asked tempo and metre back from a request text in `include/midigenesis/orchestration/factory_prompt.h` and `src/orchestration/factory_prompt.cpp`: a tempo line directly followed by a metre line; two different pairs mean unknown (FR-009, Clarifications)
- [X] T012 [US3] Find the request (pinned prompt, beside the reply, one folder up from `attempt-…`), compare with the first tempo and metre events of the built song and add `remarks` in `include/midigenesis/orchestration/factory_post.h` and `src/orchestration/factory_post.cpp` (FR-009 to FR-012)
- [X] T013 [US3] Give the archived asked tempo to the re-proof in `src/orchestration/factory_reprove.cpp` (FR-012)
- [X] T014 [US3] Print the remark lines in `src/cli/factory_post_cli.cpp` (FR-010)
- [X] T015 [US3] `tests/cli/factory_compound_tempo.cmake` part 3: remark with the felt number and none with the right number, with triplets in 4/4, with a 4/4 request and without a request (AC-3); equal MIDI, state, reasons and exit code with and without the request; pinned prompt; run folder layout; re-proof of an archive with and of one without a remark
- [X] T016 [P] [US3] `tests/core/test_factory_prompt.cpp`: the read-back for both texts, two different pairs, no metre line

## Phase 6: Polish

- [X] T017 [P] Describe the tempo line, the field, the note and the remark in `docs/cli/README.md` (FR-015)
- [X] T018 Check that no sheet or guide file changed: `git diff --stat main -- resources/factory` is empty (FR-014)
- [X] T019 (2026-12-24: configured and built at 5ae0ef074e; test audit rows written in e3f1de2194; the interface index was current; core.factory_*, cli.factory_*, test_factory_panel and governance.interface_index passed, test-lists-1.log, test-lists-2.log; governance.r6_test_honesty names no test of this feature) In the shared build: configure (new test entry), build, bless the test audit rows, add the core-step row if the test runs there, regenerate the interface index if it changed, and run `^core\.factory_|^cli\.factory_|factory_panel|^governance\.(interface_index|r6_test_honesty)$`

- [X] T020 [US3] A reader's gap: `tests/cli/factory_compound_tempo.cmake` proves an archive from before the change again (request pinned, no remark in its record) and holds one whose remark was changed; the harness re-proof in `src/orchestration/factory_reprove.cpp` names no request and compares no remark, so its line without effect is removed (FR-012)

## Dependencies & Execution Order

- T001 first: it needs a build from before the change. T002 and T003 block all stories.
- US1 before US2 (T010 compares new with old). US3 needs only Phase 2.
- T006, T016 and T017 touch files no other open task of their phase touches.

## Parallel Example

T006 and T007 after T005; T017 beside T015.

## Implementation Strategy

US1 with US2 is the smallest useful step: the number is in new requests, and nothing old breaks. US3 follows on its own.

## Gate 4c review (2026-12-25)

- Checklists judged by an outside reader in this review: all met. converge.md is the group builder's first look; its only gap (FR-015 text not checked by a test) is a documentation requirement met at docs/cli/README.md:762, :2906 and :4141.
