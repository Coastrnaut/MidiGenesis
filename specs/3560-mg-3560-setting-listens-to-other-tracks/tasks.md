# Tasks: A fair-pair setting that really listens to the other tracks

**Input**: Design documents from `specs/3560-mg-3560-setting-listens-to-other-tracks/`
**Tests**: requested by the acceptance (one case per label, failing before and passing after).

## Phase 1: Foundational

- [X] T001 New Qt-free module include/midigenesis/generators/listen_context.h and src/generators/listen_context.cpp (added to mg_core in src/CMakeLists.txt): `isClash(a, b)` (1 or 11 semitones modulo 12), `listenedTracks`, `countClashes`, `fitToOtherTracks` ("nearest pitch within 6 semitones and [low, high] without a clash, lower on a tie, else left out"), `songMotif` ("the track's notes in the first bar with at least two onsets"), `placeSongMotif` (section starts in the region, or every four bars; shift order 0, -1, +1, ... ±11 inside [low, high] and without a clash; fresh notes starting in a placed span are replaced)
- [X] T002 `RegenSpec::listen`, `RegenSpec::songMotif` (songMotif needs listen: `regen.listen_required`) and the RegenReport counts `listenMoved`, `listenLeftOut`, `songMotifPlaced`, `songMotifLeftOut` in include/midigenesis/generators/edit.h; the two steps in src/generators/edit.cpp `regenerateRegion` after the context step, before the protection filter (off: unchanged)
- [X] T003 `NativeVariantOptions::listen`, `songMotif` in include/midigenesis/orchestration/variant_jobs.h, passed on in src/orchestration/variants/variant_jobs.cpp
- [X] T004 Register `fair_listen_check` (tests/core_standalone/fair_listen_check.cpp, mg_core, the session fixture) as `core.fair_listen` in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - "Fits the other tracks" is true (P1)

- [X] T005 [US1] `FairSetting::Listens`, `SideMethod::Listens`, words and the label `native, listens: fits the other tracks` in include/midigenesis/orchestration/fair_ab.h and src/orchestration/fair_ab.cpp; `checkFairRequest`: whole song allowed; `fair_ab.drum_track`, `fair_ab.no_other_tracks`; `makeFairPair`: A plain, B listens
- [X] T006 [US1] Case in tests/core_standalone/fair_listen_check.cpp: whole song, a seed whose plain version clashes with Keys: A has at least one clash, B none; records and verdict fair; the refusals store nothing

## Phase 3: User Story 2 - "Repeats the song's motif" is true (P1)

- [X] T007 [US2] `FairSetting::ListensMotif`, `SideMethod::ListensMotif`, words, label; `checkFairRequest`: `fair_ab.no_motif` when the track has no bar with two onsets; `makeFairPair`: plain made on the way, A listens, B listens and motif
- [X] T008 [US2] Case in tests/core_standalone/fair_listen_check.cpp: a song with four sections: A opens fewer than four with the motif, B all four, no clash in B

## Phase 4: User Story 3 - fair and honest (P2)

- [X] T009 [US3] `judgeFairness` accepts {Plain, Listens} and {Listens, ListensMotif} besides the existing pairs; cases in tests/core_standalone/fair_listen_check.cpp for plain against motif and old against new (not fair)
- [X] T010 [US3] Panel src/gui/fair_pair_panel.cpp: two more choices; their refusal codes shown as reasons; the whole song allowed when one works; update tests/gui/test_ab_audition.cpp for the whole song

## Phase 5: Polish

- [X] T011 Build Release through the build token; run `core.fair_listen`, `fair_ab`, `ab_audition`, regen and variant tests; then `ctest --preset agent-ninja-product`

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011.

## Converge (2026-12-18)

FR-001..FR-009 and SC-001..SC-003 are built and measured: `core.fair_listen` (whole-song "fits the other tracks": plain side A clashes, side B never; "repeats the song's motif": side A opens fewer than four sections with the motif, side B all four, also on bars 6-14; verdicts; refusals; the steps alone), `cli.candidate.fair_ab_seed_lock` unchanged, and the panel tests `test_ab_audition` and `gui.ab_audition.fair_pair` with the two new choices and the whole song allowed for them. The left-out counts live in the regeneration report (analysis A1). The product run found `std::sort` on the section starts (core.unspecified_order); now `std::stable_sort`. No unbuilt work remains.
