# Tasks: The Transcripts window names the AI text that is kept unencrypted

**Input**: Design documents from `specs/4522-mg-4522-transcripts-window-tells-the-truth/`

**Prerequisites**: plan.md, spec.md, research.md

**Tests**: asked for (the test comes first). Each names the planted fault that must turn it red.

## Phase 1: Setup

No task: existing files only.

## Phase 2: User Story 1 - The window doesn't promise more than it does (P1)

**Goal**: the window names the readable texts. **Independent test**: the window's own test.

- [ ] T001 [US1] Change defaultsApplyAndAccessibility in tests/gui/test_transcript_controls.cpp: the false sentence is gone, the four kinds and their places are named, the buttons are said not to reach them, the older statements are still there [planted: the old
  text] (FR-001 to FR-004, SC-001)
- [ ] T002 [US1] The other tests of tests/gui/test_transcript_controls.cpp, for storing and deleting, stay green unchanged (FR-005)
- [ ] T003 [US1] The text in src/gui/transcript_controls.cpp (FR-001 to FR-004)

- [ ] T005 [US1] src/ai/consent/privacy_summary.cpp and src/gui/ai_new_song_window.cpp say the same (FR-006); tests: ai content_scope_check, test_ai_new_song_window

## Phase 3: Polish

- [ ] T004 Compare the window's text with the section "Text that is kept without transcripts" in docs/guides/privacy-security.md, sentence by sentence (SC-002)

## Dependencies

T001 before T003; T004 last.

## Implementation Strategy

One story, one delivery.
