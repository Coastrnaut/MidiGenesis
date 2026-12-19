---
description: "Tasks for MG-1480 theme search"
---

# Tasks: Theme search across transforms and roles

**Input**: `specs/1480-mg-1480-evaluation-melody-and-motif-musician-interact-part-5/`

**Tests**: requested by the ledger AC (`core.theme_search.transforms_and_roles`).

## Phase 1: Setup

- [X] T001 Add src/analysis/theme_search.cpp to the mg_core source list (find where src/analysis/motif_search.cpp is listed in src/CMakeLists.txt)

## Phase 2: Foundational

- [X] T002 Declare in include/midigenesis/analysis/theme_search.h: `kThemeSearchReportSchema = "midigenesis.theme_search_report.v1"`, `ThemeSearchHit {trackIndex, track, role, voice, voiceOrder, family ("direct"|"inverted"), type, source, bar, beat, barLast, startTick, endTick, semitones, matchedNotes, themeNotes}`, `ThemeSearchReport {themeNotes, themeStart, themeEnd, onsetToleranceTicks, hits}`, `searchTheme(song, theme, options)` and `themeSearchReportJson(report, options)`

## Phase 3: User Story 1 - Find every recurrence (P1)

- [X] T003 [US1] In src/analysis/theme_search.cpp build the inverted theme (pitch' = 2·p0 − p, same onsets and durations; shift the whole inverted theme by octaves into 0..127 when needed)
- [X] T004 [US1] Run `searchMotifAllVoices` on the theme (errors returned unchanged) and on the inversion; map hits with role = `roleName(song.tracks[trackIndex].role)`
- [X] T005 [US1] Write tests/core_standalone/theme_search_check.cpp: planted song (lead with theme + transposed statement; strings track with an inverted statement; bass track with a re-rhythmed fragment; an unrelated pad line); expect a transposed lead hit, an inverted strings hit with role named, a bass hit (re_rhythmed, varied or fragmented) with role bass, no hit in the pad; MG-680 `detectDevelopments` alone finds no strings or bass hit; repeated searches give identical JSON; theme of 2 notes refused with `development.bad_motif`
- [X] T006 [US1] Register `core.theme_search.transforms_and_roles` (program `theme_search_check`, "theme_search_check: OK") in tests/generators/CMakeLists.txt

## Phase 4: User Story 2 - Direct vs inverted (P2)

- [X] T007 [US2] Name inverted types (`exact`/`transposed` → `inverted`, other → `inverted_<type>`), clear `source` on inverted hits, drop inverted hits at the same track index, voice and start tick as a direct hit, and sort by start tick, track index, voice order, family (direct first), type
- [X] T008 [US2] Write `themeSearchReportJson` per contracts/theme-search-report.md; extend the test with a symmetric theme (inverted duplicates dropped)

## Phase 5: Polish

- [X] T009 Build and run the new test plus the MG-680/687 tests (`ctest -R "development|motif_search|inner_voice|all_voices"`) to confirm they are unchanged

## Dependencies

T001/T002 → T003 → T004 → T007 → T008; T005/T006 after T004.

## Implementation strategy

MVP = US1; US2 refines naming and de-duplication.
