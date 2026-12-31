# Tasks: A locked note stays in its track

**Input**: Design documents from `/specs/4820-mg-4820-locked-note-stays-put/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/refusal-and-words.md

**Tests**: asked for by FR-006.

## Phase 1: Setup

- [ ] T001 Register the check program and its four tests in tests/cli/CMakeLists.txt

## Phase 2: User Story 1 - a locked note keeps its instrument (P1)

**Goal**: moving it is refused everywhere. **Independent Test**: `mg4820_locked_note_check rule` and `songs`.

- [ ] T002 [US1] Test the rule and the song folder in tests/core_standalone/mg4820_locked_note_check.cpp (FR-001, FR-002, FR-003, SC-001, SC-002)
- [ ] T003 [US1] Look in the note's own track in src/orchestration/state.cpp (FR-001, FR-003)
- [ ] T004 [US1] Name both tracks in src/orchestration/lock_check.cpp and src/workspace/lock_rule.cpp (FR-002)

## Phase 3: User Story 2 - dropped words are named (P2)

**Goal**: no silent drop. **Independent Test**: `mg4820_locked_note_check mcp` and `commands`.

- [ ] T005 [US2] Test both compile ways in tests/core_standalone/mg4820_locked_note_check.cpp (FR-004, FR-005, SC-003)
- [ ] T006 [US2] Let the sentence say what has the words in src/midi/lyric_marks.cpp (FR-004)
- [ ] T007 [US2] Name them in src/cli/mgl_cli.cpp, src/mcp/tools/authoring_tools.cpp and docs/cli/README.md (FR-004)

## Phase 4: Polish

- [ ] T008 Run the tests and the plants after the shared build (FR-006)

## Dependencies & Execution Order

T001 first; the stories don't depend on each other; T008 last.

## Implementation Strategy

US1 alone closes the lock gap; US2 is a message.
