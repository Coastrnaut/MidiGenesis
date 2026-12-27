# Tasks: Theme recurrence respects the theme track's entry energy (MG-3844)

**Input**: Design documents from `specs/3844-mg-3844-theme-respects-entry-energy/`
**Tests**: requested (AC-1, SC-001..004).

## Phase 1: Setup

- [X] T001 Record the earlier route's default-song MIDI hashes (59 profiles, seed 1) before any code change, from the current build, into specs/3844-mg-3844-theme-respects-entry-energy/converge.md (scratch tool run, not committed code)

## Phase 2: Foundational

- [X] T002 Add `bool themeBelowEntryEnergy = false;` (true = the earlier route: theme statements also in sections below the theme track's minimum energy) to `ComposeRequest` in include/midigenesis/generators/song.h

## Phase 3: User Story 1 - The theme track waits for its entry energy (P1)

- [X] T003 [US1] In `composeSong`, after the note-id loop and unless `themeBelowEntryEnergy`, leave out every theme-track note whose section (start + 1/8 beat) is a theme section with energy below the theme track's `minEnergy` (the lyric verse kept); count kept statements in "theme <id> recurs in N sections" and add "theme not stated in <label>: energy <e> below the <track> entry energy <m> (<k> notes)" per dropped section, in src/generators/song.cpp
- [X] T004 [US1] Write the check: every default song has 0 theme-track notes in a section below the threshold (MG-2964 section rule, 1/8 beat early); both routes compared: other tracks, sections, chords, tempo identical; theme track = earlier notes minus notes in sections below threshold, in tests/core_standalone/theme_entry_energy_check.cpp
- [X] T005 [US1] Register `core.mg3844_theme_entry_energy` (mg_core_tests, PASS_REGULAR_EXPRESSION "mg3844_theme_entry_energy_check: OK") next to core.genre_profiles.blocks_and_energy_entry in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - Every change is listed (P1)

- [X] T006 [US2] The check prints one line per changed profile (profile, track, sections, notes removed, old and new MIDI hash) and checks the count rule, in tests/core_standalone/theme_entry_energy_check.cpp
- [X] T007 [US2] Package key `themeBelowEntryEnergy` written only when true and read with default false; `reproduce` falls back to the earlier route for a request without the key when the new MIDI differs, reason "identical canonical MIDI (theme route before MG-3844)", in src/export/package.cpp
- [X] T008 [US2] The check proves the fallback: a manifest of an earlier-route song without the key reproduces identical, in tests/core_standalone/theme_entry_energy_check.cpp
- [X] T009 [US2] Run the song-composing test areas (names containing generat, song, genre, preset, package, repro, golden, recipe, cli. or mgl), list every changed golden with old and new value, update the goldens that change only through this rule, in specs/3844-mg-3844-theme-respects-entry-energy/converge.md

## Phase 5: User Story 3 - A planted early theme is caught (P2)

- [X] T010 [US3] Plant one theme-track note into a section below the threshold of a composed song; the entry check rejects it naming track and section, in tests/core_standalone/theme_entry_energy_check.cpp

## Phase 6: Polish

- [X] T011 Run `^core\.(mg3844_theme_entry_energy|genre_profiles\.blocks_and_energy_entry)$` and `^governance\.(interface_index|r6_test_honesty)$`; name any CHART-read metric change for a pinned file in converge.md (lock-r2 and Music folders untouched)

## Dependencies

T001 before T003. T002 before T003, T007. T004..T006, T008, T010 share one file (sequential). T009 after T003 and T007.

## Implementation strategy

MVP: T002, T003, T004, T005. Then listing, package fallback, goldens.

## Phase 7: Convergence

- [X] T012 Run the check's new-songs-only block (request stored without `themeEntryEnergy` regenerates the old notes; a new request is stored with the key and regenerates the new notes; a package written before MG-3844 reproduces with no fallback) in tests/core_standalone/theme_entry_energy_check.cpp per FR-004, SC-003 (partial)
- [X] T013 Re-run the golden areas and re-record only what the stored-request change leaves changed (stored requests and manifests now carry `themeEntryEnergy: true`; songs replayed from stored requests go back to the old notes), each with old and new hash in converge.md per FR-005, SC-004 (partial)
- [X] T014 Replace the reproduce-fallback wording in converge.md with the new-songs-only design per FR-004 (contradicts)

## Phase 8: Convergence

- [ ] T015 List in converge.md, with old and new hash, every golden and pin changed by the MG-3844 commits after the gate-2 join (census files, library_v7, journeys and compose_route_check, rhythm guide and MusicXML song pins, the composite report pin now held by the earlier rule plus its own new-rule pin) and correct the composite-report line, per FR-005 and SC-004 (partial)
