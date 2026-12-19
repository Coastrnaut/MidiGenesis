# Tasks: Arrange idea clips into a song form

**Input**: [spec.md](spec.md), [plan.md](plan.md), contracts/

**Tests**: the ledger acceptance test is required (FR traceability).

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0223.ac02_clips_arranged_into_form` (program `clip_form_check`, pass text `clip_form_check: OK`) in tests/workspace_alternatives.cmake

## Phase 2: Foundational

- [X] T002 Declare IdeaClip (id 1..64 bytes, unique; bars 1..64), ClipSource, FormSlot (type 1..32 bytes, name <= 64 bytes), ClipArrangement, resolveClips, arrangeClips and storeClipArrangement in include/midigenesis/arrange/clip_form.h

## Phase 3: User Story 1 - Build a song from my sketches (P1)

- [X] T003 [US1] Implement resolveClips (revision id, named version, branch; arrange.clip_unknown, arrange.clip_range) in src/arrange/clip_form.cpp
- [X] T004 [US1] Implement arrangeClips in src/arrange/clip_form.cpp: consecutive sections, labels '<Type> <n>' or the slot name, notes and chords moved and cut at the clip end (counted), tracks by stable id, head tempo/key/metre/settings kept, form letters by first use
- [X] T005 [US1] Implement storeClipArrangement (one manual_edit by the person through DocumentBridge::commitEnvelope, reason with the form letters) in src/arrange/clip_form.cpp
- [X] T006 [P] [US1] Write tests/core_standalone/clip_form_check.cpp part 1: three planted clips in versions, form Verse/Chorus/Verse/Chorus/Bridge/Chorus, check sections, notes per section, chords (one cut at the clip end), form ABABCB, one stored version

## Phase 4: User Story 2 - Clear refusals (P2)

- [X] T007 [US2] Implement refusals arrange.clip_meter, arrange.form_empty, arrange.form_limit in src/arrange/clip_form.cpp
- [X] T008 [US2] Extend tests/core_standalone/clip_form_check.cpp: metre, unknown clip, range, empty form, limits and stale head each refused with nothing stored

## Phase 5: Polish

- [X] T009 Build agent-ninja-release and run the feature test

## Dependencies

Setup -> Foundational -> US1 -> US2 -> Polish. Test tasks marked [P] can be written beside the implementation tasks of
the same story (different file).

## Implementation Strategy

MVP is User Story 1; User Story 2 adds the refusal and nothing-written checks to the same test.
