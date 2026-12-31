# Tasks: analyze says why there is no chord-tone share

**Input**: Design documents from `specs/4739-mg-4739-analyze-chord-tone-time-reason/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/melody-chord-fit.md, quickstart.md

**Tests**: wanted by the spec (its independent test), each with a plant that must turn it red.

## Phase 1: Setup

- [x] T001 (`closeout/boxes-gate12.md` at 6ce317f03b; cli.analyze_no_chords green in gate 11, MG-1807 run 20261228T052659Z) Write a plan without chords in tests/cli/fixtures/mg4739-no-chords.mgl
- [x] T002 (`closeout/boxes-gate12.md` at 6ce317f03b; tests/cli/CMakeLists.txt:138, cli.analyze_no_chords ran green in gate 11, MG-1807 run 20261228T052659Z) Register `cli.analyze_no_chords` in tests/cli/CMakeLists.txt

## Phase 2: Foundational

None. The change has one place and needs nothing before it.

## Phase 3: User Story 1 - A song without chords gets no false zero (Priority: P1)

**Goal**: null and a reason instead of a false 0; nothing changes for a song with chords.

**Independent Test**: analyze one song without chords and one with chords through the real program.

- [x] T003 (`closeout/boxes-gate12.md` at 6ce317f03b; cli.analyze_no_chords green in gate 11, MG-1807 run 20261228T052659Z) [US1] Test a plan without chords, a MIDI file and a project with chords in tests/cli/analyze_no_chords_mg4739.cmake: null, null and "no chord map" without chords (FR-001, FR-002, SC-001); numbers and no `reason` with chords (FR-004)
- [x] T004 (`closeout/boxes-gate12.md` at 6ce317f03b; cli.analyze_no_chords green in gate 11, MG-1807 run 20261228T052659Z) [US1] For a song without chords print null for `chord_tone_time` and `strong_beat_chord_tones` and add `reason` "no chord map" to each track of `melodyChordFit` in src/cli/main.cpp; the other values stay (FR-001 to FR-004)
- [x] T005 (`closeout/boxes-gate12.md` at 6ce317f03b: docs/cli/README.md:2777-2779 read) [P] [US1] Say in docs/cli/README.md when the two shares are null (FR-005)

## Phase 4: Polish

- [x] T006 (`closeout/converge-small-g14.md` at df291d4928; cli.r6_studio_analyze_seeds green in gate 12, MG-1807 run 20261228T161514Z) Compare the output for one song with chords from the program before and after the change, byte for byte, as in quickstart.md of this feature (SC-002)
- [x] T007 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 3896 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Plants in src/cli/main.cpp, one at a time: the false 0 is back; the reason is always written. `cli.analyze_no_chords` is red for each and green without

## Dependencies & Execution Order

T001 and T002 before T003. T003 is red until T004. T006 and T007 last; both need a build.

**Parallel**: T005 beside T003 and T004.

## Implementation Strategy

There is one user story, so it is the whole delivery.
