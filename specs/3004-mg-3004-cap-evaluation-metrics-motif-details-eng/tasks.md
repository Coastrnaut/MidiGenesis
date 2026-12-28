# Tasks: MG-3004 Motif details

**Input**: spec.md, plan.md, data-model.md, contracts/motif-details.md, research.md
**Tests**: requested by the ledger (a planted run per ask must be rejected).

**Feature CTest regex**: `^(analysis\.motif_details_(relatives|occurrences|chosen|planted)|backlog\.cap_0234\.ac01_untagged_motif_found_ostinato_not|cli\.studio_melody_motifs_(shared|details)|governance\.(interface_index|r6_test_honesty))$`

**Planted faults (each must be rejected by `analysis.motif_details_planted`)**:
- PF-1 (AC-1) the transposed return in bar 5 listed as a fourth literal place.
- PF-2 (AC-1) the transposed return labelled `rhythm_changed`.
- PF-3 (AC-2) the pickup place counted in its downbeat bar only (`first_bar` 2, `pickup` false).
- PF-4 (AC-2) with `start` "1:4.5" given, `chosen` missing and the automatic motif reported in its place.
- PF-5 (AC-3) a five-note one-pitch motif with `static` false.

The test builds the correct JSON, applies each fault to a copy, and requires the checker in the test (which recomputes kinds, bars, pickup and static from the planted notes) to reject all 5 and accept the unchanged JSON.

**Split**: Phases 1-4 are MG-3004a (AC-1, AC-3); Phase 5 is MG-3004b (AC-2). Phase 6 closes whichever half is built (PF-3, PF-4 only with MG-3004b).

## Phase 1: Setup

- [x] T001 (build-c.log rc 0; the detail types live in the new motif_details.h so motif_discovery.h stays unchanged, FR-008) Extend `include/midigenesis/analysis/motif_discovery.h`: add to `MotifPlace` `int firstBar, lastBar; bool pickup; int downbeatBar;` (1-based, downbeatBar 0 when not pickup); add `struct MotifRelative { MotifPlace place; std::string kind; int semitones; int changedOnsets, changedLengths; }`; add to `DiscoveredMotif` `std::vector<MotifRelative> relatives; bool relativesTruncated; bool staticPitch;`, to `DiscoveredOstinato` `bool staticPitch; int firstBar, lastBar;`; keep every existing member and default
- [x] T002 (test-final3.log: analysis.motif_details_relatives, occurrences, chosen, planted passed) [P] Register `motif_details_check` in `tests/analysis/CMakeLists.txt` (pattern lines 158-166) with entries `analysis.motif_details_relatives|occurrences|chosen|planted`, `PASS_REGULAR_EXPRESSION "motif_details_check <case>: OK"`, `TIMEOUT 300`
- [x] T003 (test-final3.log: governance.r6_test_honesty passed with entry g15-motif-details-check-mg3004, a name pattern, since mg_core_tests already has the test-runners entry) [P] Reviewed entry for program `motif_details_check` (id MG-3004, reason "planted melodies with known places and relatives; OK only after every check") in `tests/r6/end_user_paths/honesty-reasons.json`

## Phase 2: Foundational

- [x] T004 (test-final3.log: motif_details_chosen and relatives passed; in motif_details.cpp `occurrenceAt`) In `src/analysis/motif_discovery.cpp`, a helper that fills `firstBar` = `tickToBar(start).bar + 1`, `lastBar` = `tickToBar(end - 1).bar + 1`, and pickup per FR-004 (first note not on a bar line, i.e. `barToTick(tickToBar(start).bar) != start`, and some later note starts at or after `barToTick(tickToBar(start).bar + 1)`; `downbeatBar` = that bar + 1); call it for every place after `discoverInTrack` so discovery order and results stay as they are (needs the `Composition`'s `TimeMap`, so annotate in `discoverMotifs`)

## Phase 3: User Story 1 - playable pairs and labelled relatives (P1, MG-3004a)

**Independent test**: `analysis.motif_details_relatives`

- [x] T005 (test-final3.log: motif_details_relatives passed; red under planted-mg3004-transposed-relatives-dropped) [US1] `tests/analysis/motif_details_check.cpp` case `relatives`: one part, 4/4; bar 1 figure {60,64,67,65,62} in rhythm {240,240,480,240,720}; bar 3 the same; bar 5 the same rhythm at +7; bar 7 the same pitches in {360,120,480,240,720}; bar 9 +5 and the bar-7 rhythm. Expect places bars 1-1 and 3-3 with `loop_bars` "1-1", "3-3"; relatives: transposed +7 at bar 5, rhythm_changed at bar 7 with its counts; nothing at bar 9; motif count and places equal to `discoverMotifs` before the change (assert the same pitches and place starts)
- [x] T006 (test-final3.log: motif_details_relatives passed; in motif_details.cpp `detailOf`, cap 64) [US1] Relatives search in `src/analysis/motif_discovery.cpp` per motif on the same part's `melodyLine`: every window of the motif's length not overlapping a literal place or an earlier relative; transposed when offsets and durations equal and intervals equal and first pitch differs (semitones = difference); rhythm_changed when pitches equal and offsets or durations differ (count changed offsets and changed durations); precedence transposed over rhythm_changed, earlier over later; at most 64 by start, `relativesTruncated` when more; ostinatos get none
- [x] T007 (test-final3.log: cli.studio_melody_motifs_details passed; written by addMotifDetailsJson beside the unchanged motifDiscoveryJson) [US1] JSON in `motifDiscoveryJson` (`src/analysis/motif_discovery.cpp:138`): add to each place `first_bar`, `last_bar`, `loop_bars` ("A-B", the form `render --loop-bars` parses, src/cli/main.cpp:1173-1177), `pickup`, `downbeat_bar` (only when pickup); per motif `relatives` (each: kind, semitones or changed_onsets + changed_lengths, start, position, end, note_ids, first_bar, last_bar, loop_bars, section, pickup, downbeat_bar), `relatives_truncated`; per ostinato `first_bar`, `last_bar`, `loop_bars`; existing keys keep their values

## Phase 4: User Story 3 - occurrences annotated, static flagged (P2, MG-3004a)

**Independent test**: `analysis.motif_details_occurrences`

- [x] T008 (test-final3.log: motif_details_occurrences passed; red under planted-mg3004-static-never-flagged) [US3] Case `occurrences` in `tests/analysis/motif_details_check.cpp`: sections "verse" (bars 1-4) and "chorus" (bars 5-8); the melodic motif in bars 1 and 5 → sections "verse" and "chorus"; a one-pitch figure (five 62s in a dotted rhythm) in bars 2 and 6 → `static` true, the melodic motif `static` false; a copy without sections → `section` null; a 3/4 bar inserted before bar 5 → bars still match `tickToBar`
- [x] T009 (test-final3.log: motif_details_occurrences passed) [US3] In `src/analysis/motif_discovery.cpp`: `section` = label of the section with `startBar <= bar-1 < startBar + bars` (first in stored order), null without sections; `staticPitch` for motifs and ostinatos = one distinct pitch; JSON `section` on places and relatives, `static` on motifs and ostinatos
- [x] T010 (test-final3.log: cli.studio_melody_motifs_details and governance.r6_studio_catalog_docs passed) [US3] Update the output descriptions of `motifsCatalog` in `src/cli/studio/studio_song_measure.cpp:96-118` (motifs, ostinatos item descriptions name the new keys); add `cli.studio_melody_motifs_details` to `tests/cli/CMakeLists.txt` next to `cli.studio_melody_motifs_shared` (a cmake script under `tests/cli/` that runs `studio melody motifs --json` on a planted song and checks `loop_bars` and `static` with `string(JSON ...)`)

## Phase 5: User Story 2 - chosen start and pickup (P2, MG-3004b)

**Independent test**: `analysis.motif_details_chosen`

- [x] T011 (test-final3.log: motif_details_chosen passed; red under planted-mg3004-chosen-start-ignored) [US2] Case `chosen` in `tests/analysis/motif_details_check.cpp`: 4/4; a pickup eighth at bar 1 beat 4.5 then four notes in bar 2; the same at bar 3 beat 4.5 and bar 4. With `ChosenStart{track 0, bar 1, beat 4.5, notes 5}` → `chosen` with places at bars 1-2 and 3-4, `pickup` true, `downbeat_bar` 2 and 4; refusals: start on no note (studio.usage.start naming "1:3"), notes 9 (out of range), notes beyond the part's end (message has the count left), a drum part (studio.usage.track); no start → no `chosen`
- [x] T012 (test-final3.log: motif_details_chosen passed; ChosenStart and motifDetails in motif_details.h) [US2] `struct ChosenStart { int track; int bar; double beat; int notes = 4; }` in `include/midigenesis/analysis/motif_discovery.h`, `MotifDiscovery::chosen` (`std::optional<DiscoveredMotif>`), and `discoverMotifs(c, track, std::optional<ChosenStart> chosen = std::nullopt)` (existing callers unchanged); in `src/analysis/motif_discovery.cpp` the start tick = `barToTick(bar-1) + (beat-1) * ticksPerBeat(bar-1)` (a beat is the metre's denominator note, as `TimeMap::ticksPerBeat` and the report's positions count it; beats in halves only); the figure from the melody-line note starting exactly there; its literal places (may be 1) and relatives as in T006; errors per data-model.md validation
- [x] T013 (test-final3.log: cli.studio_melody_motifs_details passed, with the three refusals) [US2] In `src/cli/studio/studio_song_measure.cpp`: params `start` ("BAR:BEAT") and `start_notes` ("4".."8") added to `motifsCatalog` params schema; `cmdMelodyMotifs` refuses `start` without `track` and malformed values with studio.usage.params, passes `ChosenStart`, maps start errors to studio.usage.start; JSON `chosen` written only when given; extend `cli.studio_melody_motifs_details` (T010) with three refusals: `start` without `track` → studio.usage.params, `start` "1:x" → studio.usage.params, `start` on no note → studio.usage.start

## Phase 6: Planted rejection and polish

- [x] T014 (test-final3.log: motif_details_planted passed) Case `planted` in `tests/analysis/motif_details_check.cpp`: PF-1, PF-2, PF-5 (MG-3004a) and PF-3, PF-4 (MG-3004b) rejected; unchanged JSON accepted
- [x] T015 (regen.log "interface index written"; test-final3.log: governance.interface_index passed) Regenerate `tests/resources/generated/reference/interfaces/interface-index.json` with `tests/governance/interface_index/interface_index.cmake` `-DMODE=write`, then `-DMODE=check` must print "0 defects"
- [x] T016 (build-m2.log rc 0; test-final3.log: feature regex and ^cli\.studio_melody passed) Build `mg_core_tests midigenesis_studio_core midigenesis` through the build token and run the feature regex plus the studio suite touched (`^cli\.studio_melody`); no provider call, no network

## Dependencies

T001 → T004 → US1 (T005-T007) → US3 (T008-T010) → [MG-3004a done: T014 with PF-1/2/5, T015, T016] → US2 (T011-T013) → T014 (PF-3/4), T015, T016. T002/T003 beside T001.

## Implementation strategy

MVP = MG-3004a (US1 + US3), about 3 hours; MG-3004b (US2) about 1.5-2 hours on top. Files shared with other ids: none in this group.

## Convergence (outside read, gate 6, 2026-12-25)

- [x] T017 (t1.log: analysis.motif_details_chosen and cli.studio_melody_motifs_details passed) `chosen.start` is the "BAR:BEAT" text given (contracts/motif-details.md), in src/analysis/motif_details.cpp and src/cli/studio/studio_song_measure.cpp; tested in `analysis.motif_details_chosen` and `cli.studio_melody_motifs_details`
- [x] T018 (t1.log: analysis.motif_details_occurrences and _chosen passed) `static` checked by value, true and false, for an ostinato and for the chosen motif in tests/analysis/motif_details_check.cpp
- [x] T019 (wording checked against src/cli/studio/studio_song_measure.cpp:96 and contracts/motif-details.md; t1.log: cli.studio_melody_motifs_details passed) Wording: CHK018 says 64; data-model.md says studio.usage.params for `start_notes` outside 4..8, as the code and the contract do
