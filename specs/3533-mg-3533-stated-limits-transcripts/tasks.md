# Tasks: Product limits are stated, and deleted transcripts are gone (MG-3533)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

## Phase 1: User Story 1 - stated limits (P1)

- [x] T001 [P] [US1] Apply E2 to `docs/guides/privacy-security.md` "Nothing before you accept" (FR-001).
- [x] T002 [P] [US1] Apply E3 to `docs/guides/privacy-security.md` after "MidiGenesis cannot see what a local server
  forwards or what a provider keeps." (FR-002).
- [x] T003 [P] [US1] Apply E4 to the introduction of `docs/guides/professional.md` (FR-003).
- [x] T004 [P] [US1] Apply E5 after the "Recover song" choices of `docs/guides/professional.md` (FR-004).
- [x] T005 [US1] E7 reason recorded in research.md "Row dispositions" (FR-005).

## Phase 2: User Story 2 - deleted transcripts are gone (P1)

- [x] T006 [US2] Add the case `deletedTextIsInNoWorkspaceFile` to `tests/gui/test_transcript_controls.cpp` (FR-006).

## Phase 3: Polish

- [x] T007 Build Release and run the quickstart tests through the tokens; on a hit after deletion stop and report the
  file to the lead (FR-007); record the result in quickstart.md (SC-002..SC-004).

## Dependencies

T001-T005 and T006 are independent; T007 follows both.
