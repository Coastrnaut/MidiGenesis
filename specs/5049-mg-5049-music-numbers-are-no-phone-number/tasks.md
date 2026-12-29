# Tasks: Numbers of the music are no phone number (MG-5049)

**Input**: specs/5049-mg-5049-music-numbers-are-no-phone-number/ (spec, plan, research, data-model, quickstart)
**Tests**: required. A box is ticked only from a named log of the shared build.

## Phase 1: Setup

None: the check, its test and its sentence files exist.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - The notes of the song stay in the text (P1)

**Independent test**: `core.brief_personal` (the lines of clean.txt give no finding)

- [ ] T001 [US1] Add three sentences with "1 5 6 4 1 5 6 4", "60 62 64 65 67" and "12 8 12 8 12 8" to tests/fixtures/brief_personal/clean.txt (SC-001)
- [ ] T002 [US1] Add the condition of FR-001 and FR-002 to the phone part of `scanContacts` in src/ai/consent/brief_personal.cpp

## Phase 4: User Story 2 - Phone numbers are still found (P1)

**Independent test**: `core.brief_personal` (the lines of planted.txt are flagged with their kind)

- [ ] T003 [US2] Add seven sentences with invented phone numbers (the five of the specification, small groups with "+" and with dashes) to tests/fixtures/brief_personal/planted.txt (FR-004, SC-002)

## Phase 5: Polish

- [ ] T004 Planted fault: leave the condition out of src/ai/consent/brief_personal.cpp; `core.brief_personal` must turn red; note the log in plan.md "Results"
- [ ] T005 Run `brief_personal|proof_e|sentence_song` (FR-003: every earlier line keeps its result) and note the log in plan.md

## Dependencies

T001 and T003 can be written side by side; T002 before T004 and T005. Smallest useful part: User Story 1.
