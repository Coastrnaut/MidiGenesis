# Tasks: Chord-aware generator output for splices (MG-3646)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: requested (`cli.preview_fit`).

Golden hashes taken from the Release build before any code change (FR-010, SC-004):
`preview af_arch --seed 3` = 869699227f1e8c206e45837fb2bd29de2aa39da271d0da7406151226f4a7f630,
`preview drums_breakbeat --seed 3` = a56973af94151314af784026f1fb0418049e548ec65324f7b820dc5c56904bd7,
`generate --seed 4 --bars 8` = b0a627c0cf85dc31eb7cff328bf599e369989f76f6152956cd39a8d90e3bcadb.

## Phase 1: Setup

- [x] T001 Build the synthetic version-2 chart with CHORDS lines at test time from funk-002 (CHART 2 plus two CHORDS lines in section 3; written to the test folder as fit-v2.mgchart, so no new fixture file) (A minor, two sections, a pitched lane besides the target lane)

## Phase 2: Foundational

- [x] T002 Declare the plan, estimate, fit and report functions in include/midigenesis/generators/chord_fit.h (data-model: plan "1..64 entries", source "given | diatonic | declared | estimated", rule "chord | key")
- [x] T003 Implement parseChordPlan (fit.plan_empty, fit.plan_chord, fit.plan_long), diatonicPlan (degrees 0, 5, 2, 6) and planAt in src/generators/chord_fit.cpp
- [x] T004 Implement fitNotes (isStrongBeat, nearest pitch 1..6, ties down, 0..127, no same-start duplicate) and fitReportJson in src/generators/chord_fit.cpp
- [x] T005 Implement estimateBarChords (36 triads, duration-weighted, in-key then lower root then major/minor/diminished; empty bar repeats or tonic) in src/generators/chord_fit.cpp

## Phase 3: User Story 1 - key and chord plan for preview (P1)

- [x] T006 [US1] Add preview options key, chords, fit-report and the [cli.fit] refusals in src/cli/main.cpp; build the fitted context (fixture tempo and metre, start bar as given), fit pitched output, print the fit line, write the report atomically
- [x] T007 [US1] Write tests/cli/preview_fit.cmake parts for A:minor, A:harmonic_minor and diatonic default (100% chord tones on strong beats, 100% scale tones) and register cli.preview_fit in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - fit to a parent section (P1)

- [x] T008 [US2] Add fit-parent, dialect, section, lane in src/cli/main.cpp: read the chart, key (declared, else estimateKey), declared chords inside the section else estimateBarChords excluding the lane, section tempo, metre and bars, start bar 0; refusals for --start-bar, --key, --chords, missing dialect or section, section out of range, unknown lane
- [x] T009 [US2] Extend tests/cli/preview_fit.cmake: declared source on fit-v2.mgchart, estimated source on funk-002.mgchart, chart-replace splice of the fitted preview passes the lowest-note-in-chord rule where the unfitted preview fails

## Phase 5: User Story 3 - determinism and report (P2)

- [x] T010 [US3] Extend tests/cli/preview_fit.cmake: two identical runs give identical MIDI and report; the report lists index, start, from, to, rule

## Phase 6: User Story 4 - generate over a plan (P3)

- [x] T011 [US4] Add generate options chords, fit-parent, dialect, section, lane, fit-report in src/cli/main.cpp: song chord list = plan cycled per bar, fit each pitched non-drum track, one fit line per track
- [x] T012 [US4] Extend tests/cli/preview_fit.cmake: generate --key A:minor --chords i,iv,v,i --bars 8 meets the rule on every pitched track

## Phase 7: User Story 5 - unchanged output (P1)

- [x] T013 [US5] Extend tests/cli/preview_fit.cmake with the three golden hashes above and the refusal cases (exit 5, nothing written)

## Phase 8: Polish

- [x] T014 [P] Document the options in docs/cli/README.md and update tests/cli/studio/audit/coverage-map.json if the audit lists preview or generate options
- [ ] T015 Build (agent-ninja-release through the build token) and run cli.preview_fit plus the cli, generators and catalogue targeted tests

## Dependencies

T001-T005 before every story. US1 before US2 (same CLI path), US3 and US5 test the same paths, US4 after T004. T014 is independent.

## Implementation strategy

MVP: US1 + US5 (preview over a key and plan, unchanged output). Then US2 (the splice Music needs), US3, US4.

## Phase 9: Convergence

- [x] T016 [US4] Cover generate --fit-parent in tests/cli/preview_fit.cmake (declared v2 plan cycled over the song, parent key) per FR-004 (partial)
