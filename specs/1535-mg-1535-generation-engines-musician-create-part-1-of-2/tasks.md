# Tasks: Accompaniment that follows a played part (MG-1535)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/accompany.md, quickstart.md
**Tests**: requested by the acceptance criterion (`backlog.cap_0180.ac01_accompaniment_follows_played_tempo`).

## Phase 1: Setup

- [X] T001 Register `accompany_check` (links mg_core) and the CTest `backlog.cap_0180.ac01_accompaniment_follows_played_tempo` (pass text `accompany_check: OK`, TIMEOUT 300) in tests/generators/CMakeLists.txt
- [X] T002 Add the dropped-list row for the new test, sorted, in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T003 Declare `AccompanyOptions` (grammar "pop", splitBars true, chord register 48..67, bass register 36..52, strongTolerance -1 meaning ppq / 8), `AccompanyReport` (spans, strongNotes, strongChordTones, strongShare, firstBarBpm, firstBar, lastBar) and `accompanyPlayedPart` in include/midigenesis/generators/harmonize.h

## Phase 3: User Story 1 - the played tempo (P1)

**Independent test**: 92 BPM and 92-then-76 BPM (3/4) parts give the same tempo map and bar times; a planted fixed-120 accompaniment fails.

- [X] T004 [US1] Implement `accompanyPlayedPart` in src/generators/harmonize.cpp: refusals (`accompany.unknown_track`, `accompany.unpitched_part`, `accompany.empty_part`), copy timeMap, key, keyChanges, keyDeclared, tempoDeclared; copy the played track; title "<title> (accompaniment)"
- [X] T005 [US1] Tempo cases in tests/core_standalone/accompany_check.cpp: tempo map equality, every bar start equal in microseconds, never 120 BPM, determinism, tempoDeclared kept, planted fixed-120 copy rejected by the same check

## Phase 4: User Story 2 - the played harmony (P1)

**Independent test**: planted Dm-Bb-F-C arpeggio: every strong-beat note is a chord tone; bass notes are roots; transposed input changes the chords.

- [X] T006 [US2] In src/generators/harmonize.cpp harmonize the played notes over `melodyBarRange` (tolerance ppq / 8 unless set), store chords, add `CHORDS` (role Chords, channel 1, `chordTrackNotes`) and `BASS` (role Bass, channel 2, program 32, root held per span, lowest pitch in the bass register); fill the report
- [X] T007 [US2] Harmony cases in tests/core_standalone/accompany_check.cpp: chord-tone share 1.0 for the arpeggio, chord-track tones, bass roots, transposed input changes the chords, refusals, late-starting part covers only its bars

## Phase 5: Polish

- [X] T008 Build `mg_core_tests`; run `^backlog\.cap_0180\.ac01_`
- [X] T009 Interface index and test-honesty checks (no new schema, CLI or MCP surface; new driver entry only if required)

## Dependencies

T001-T003 first; T004 before T006; T005 and T007 share one file (sequential).

## Implementation strategy

MVP = US1 (timing). US2 adds harmony and the tracks.
