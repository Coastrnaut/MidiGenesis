# Tasks: analyze says why there is no chord-tone share

**Input**: Design documents from `specs/4739-mg-4739-analyze-chord-tone-time-reason/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/melody-chord-fit.md, quickstart.md

**Tests**: wanted by the spec (its independent test), each with a plant that must turn it red.

## Phase 1: Setup

- [ ] T001 Write a plan without chords in tests/cli/fixtures/mg4739-no-chords.mgl
- [ ] T002 Register `cli.analyze_no_chords` in tests/cli/CMakeLists.txt

## Phase 2: Foundational

None. The change has one place and needs nothing before it.

## Phase 3: User Story 1 - A song without chords gets no false zero (Priority: P1)

**Goal**: null and a reason instead of a false 0; nothing changes for a song with chords.

**Independent Test**: analyze one song without chords and one with chords through the real program.

- [ ] T003 [US1] Test a plan without chords, a MIDI file and a project with chords in tests/cli/analyze_no_chords_mg4739.cmake: null, null and "no chord map" without chords (FR-001, FR-002, SC-001); numbers and no `reason` with chords (FR-004)
- [ ] T004 [US1] For a song without chords print null for `chord_tone_time` and `strong_beat_chord_tones` and add `reason` "no chord map" to each track of `melodyChordFit` in src/cli/main.cpp; the other values stay (FR-001 to FR-004)
- [ ] T005 [P] [US1] Say in docs/cli/README.md when the two shares are null (FR-005)

## Phase 4: Polish

- [ ] T006 Compare the output for one song with chords from the program before and after the change, byte for byte, as in quickstart.md of this feature (SC-002)
- [ ] T007 Plants in src/cli/main.cpp, one at a time: the false 0 is back; the reason is always written. `cli.analyze_no_chords` is red for each and green without

## Dependencies & Execution Order

T001 and T002 before T003. T003 is red until T004. T006 and T007 last; both need a build.

**Parallel**: T005 beside T003 and T004.

## Implementation Strategy

There is one user story, so it is the whole delivery.
