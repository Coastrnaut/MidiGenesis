# Tasks: Enter doesn't store a pasted Claude key

**Input**: Design documents from `specs/5100-mg-5100-enter-keeps-pasted-key/`

**Tests**: asked for by SC-002. A task is ticked only from a build or test log. Written code isn't enough.

## Phase 1: Setup

No task: `test_settings_window` is registered.

## Phase 2: Foundational

- [ ] T001 MG-5007 is in the same build: no button of the page answers to Enter and the window ignores it, in src/gui/ai_settings_page.cpp and src/gui/settings_window.cpp

## Phase 3: User Story 1 - Enter keeps the stored key (P1)

**Goal**: only "Replace key" stores a pasted key. **Independent Test**: `enterStoresNoPastedKey`.

- [ ] T002 [US1] Test both Enter keys in every field with a pasted invented key over an invented store, then the button with the space key (US1.1, US1.2, FR-001 to FR-003), in tests/gui/test_settings_window.cpp

## Phase 4: Polish

- [ ] T003 Build and run specs/5100-mg-5100-enter-keeps-pasted-key/quickstart.md, with the log named in the final report
- [ ] T004 The planted fault of specs/5100-mg-5100-enter-keeps-pasted-key/quickstart.md seen red (SC-002); the patch file stays outside the repository
- [ ] T005 After the join with MG-4855: the test passes on the page with its new button in src/gui/ai_settings_page.cpp

## Dependencies & Execution Order

T001, T002, T003, T004; T005 when MG-4855 is joined. Nothing runs side by side: it is one test in one file.

## Implementation Strategy

User Story 1 is the whole feature.
