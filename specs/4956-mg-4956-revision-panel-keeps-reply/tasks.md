# Tasks: The answer to a paid revision request is kept

**Input**: Design documents from `specs/4956-mg-4956-revision-panel-keeps-reply/`

**Tests**: asked for by SC-004. A task is ticked only from a build or test log. Written code isn't enough.

## Phase 1: Setup

No task: the build finds a new test file in tests/gui by itself.

## Phase 2: Foundational

- [ ] T001 The panel takes a way to open the song's store on another thread, asked for before each send, in src/gui/revision_request_panel.h and src/gui/revision_request_panel.cpp
- [ ] T002 The studio hands it over (FR-001) in src/gui/compare_dock.h, src/gui/compare_dock.cpp and src/gui/studio_shell.cpp

## Phase 3: User Story 1 - The paid answer is in the song (P1)

**Goal**: the outcome is stored without the panel. **Independent Test**: `panelGone`, `songClosed`, `throughTheStudio`.

- [ ] T003 [US1] Tests with a held stand-in: panel gone, song closed, the real window, failure and refusal, open panel, no second connection, in tests/gui/test_revision_reply_kept.cpp
- [ ] T004 [US1] The background step stores the outcome; the panel stores only when that failed (FR-001 to FR-004) in src/gui/revision_request_panel.cpp

## Phase 4: User Story 2 - A request that still runs isn't sent twice (P1)

**Goal**: no second send while the answer is awaited. **Independent Test**: `notSentTwice`.

- [ ] T005 [US2] Test with a second panel during the send and after it in tests/gui/test_revision_reply_kept.cpp
- [ ] T006 [US2] The program's list of running requests, asked before any question (FR-005) in src/gui/revision_request_panel.cpp

## Phase 5: User Story 3 - Closing the variant panel doesn't hang (P3)

**Goal**: gone within 1 second. **Independent Test**: `variantPanelCloses`, `providerVariantIsWaitedFor`.

- [ ] T007 [US3] Tests with a held generator, offline and a provider's, in tests/gui/test_revision_reply_kept.cpp
- [ ] T008 [US3] Closing waits only for a provider's generator, and work that hasn't begun isn't begun (FR-006 to FR-008), in src/gui/variant_generation_panel.h and src/gui/variant_generation_panel.cpp

## Phase 6: Polish

- [ ] T009 Build and run specs/4956-mg-4956-revision-panel-keeps-reply/quickstart.md, with the log named in the final report
- [ ] T010 Each planted fault of specs/4956-mg-4956-revision-panel-keeps-reply/quickstart.md seen red (SC-004); the patch files stay outside the repository
- [ ] T011 Read that no source file of the program gives either panel a provider (FR-009), in src/gui

## Dependencies & Execution Order

T001 before T002, T004 and T006. The stories don't depend on each other after that. T009 to T011 last.

## Parallel Example

T008 can be written beside T004: other files. The tests share one file.

## Implementation Strategy

User Stories 1 and 2 belong together before any provider is connected. User Story 3 is a convenience.
