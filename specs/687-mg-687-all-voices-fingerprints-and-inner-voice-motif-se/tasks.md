# Tasks: All-voices fingerprints and inner-voice motif search (MG-687)

**Input**: specs/687-mg-687-all-voices-fingerprints-and-inner-voice-motif-se/ (spec.md, plan.md, research.md, data-model.md, contracts/)
**Tests**: required by the spec (FR-010): `core.r6_inner_voice_motif`, `core.r6_all_voices_fingerprint`.

## Phase 1: Setup

- [X] T001 Register `core.r6_inner_voice_motif` and `core.r6_all_voices_fingerprint` (args `${MG_FIXTURE_DIR}` and `tests/r6/transforms/labels`, PASS_REGULAR_EXPRESSION `<name>_check: OK`) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare `VoiceLine`, `kMaxVoiceRanks = 8`, `voiceLines(const Track&)`, `MotifSearchVoice`, `MotifSearchHit`, `MotifSearchReport`, `kMotifSearchReportSchema`, `searchMotifAllVoices`, `motifSearchReportJson` in include/midigenesis/analysis/motif_search.h
- [X] T003 Implement `voiceLines` in src/analysis/motif_search.cpp: "topK is the K-th highest distinct pitch at onsets with at least K pitches; bottomK the K-th lowest; a line identical to an earlier one is dropped; empty lines are dropped"; zero-duration notes ignored; equal pitch at one onset keeps the first note (so top1 equals the skyline)

## Phase 3: User Story 1 - motif found in every voice (P1)

**Independent test**: hand-built pad with the motif in its middle and bottom voice; golden `inner_voice` plantings.

- [X] T004 [US1] Implement `searchMotifAllVoices` in src/analysis/motif_search.cpp: one-track view per voice line of every pitched track (role not Drums/Percussion, channel != 9, has notes), `detectDevelopments` unchanged, map back track index/voice, dedupe by (track, start, end, type, semitones) keeping the first voice, order start/track/voice/type; refusal `development.no_top_voice` when no pitched track; motif refusal passed through
- [X] T005 [US1] Implement `motifSearchReportJson` per contracts/motif-search-report.md in src/analysis/motif_search.cpp
- [X] T006 [US1] Write tests/core_standalone/r6_inner_voice_motif_check.cpp: hand-built top2 transposed and bottom1 augmented 2/1 found with right voice and type, MG-680 finds neither; every golden `inner_voice` planting found (transposed or exact, labelled track, start inside the window); negative control with planted notes deleted; refusals; JSON schema and byte-identical rerun

## Phase 4: User Story 2 - top-voice results unchanged (P1)

- [X] T007 [US2] In tests/core_standalone/r6_inner_voice_motif_check.cpp compare, for every golden planting (all transforms), the `top1` hits of the MG-680 track with the MG-680 report occurrences field by field (type, source, bar, beat, bar_last, ticks, semitones, sizes, alternatives)
- [X] T008 [US2] In tests/core_standalone/r6_all_voices_fingerprint_check.cpp compare the default fingerprint with a frozen in-test copy of the pre-feature skyline rule on the 24 golden input songs (units, occurrence track/start/end/note ids)

## Phase 5: User Story 3 - near-duplicate similarity on the same fingerprints (P2)

- [X] T009 [US3] Add `FingerprintVoices {Top, All}`, `fingerprintVoicesName`, `UnitOccurrence::voice`, `DiversityOptions::voices` and the voice parameter of `invariantFingerprint` in include/midigenesis/analysis/diversity.h
- [X] T010 [US3] Implement the voice mode in src/analysis/diversity.cpp using `voiceLines` (top mode keeps the existing skyline path) and pass `options.voices` to every fingerprint in `analyzeBatchDiversity`
- [X] T011 [US3] In tests/core_standalone/r6_all_voices_fingerprint_check.cpp: voice split rules (duplicate pitch, varying counts, cap 8+8, monophonic single line), all mode superset of top mode, monophonic equality, shared-pad top < all similarity, batch similarity equals pairwise comparison in both modes, determinism

## Phase 5b: Performance budget (FR-011)

- [X] T014 [US1] In tests/core_standalone/r6_inner_voice_motif_check.cpp time the full metric registry run and the all-voices analysis (all-voices fingerprint + search) on the 24 golden input songs; print the ratio; fail above 2.0

## Phase 6: Polish

- [X] T012 Build Release (Ninja agent preset), run the two checks plus `core.r6_development_detector` and the diversity/variant-ranking tests
- [X] T013 Record evidence (test output summary) in specs/687-mg-687-all-voices-fingerprints-and-inner-voice-motif-se/quickstart.md and update the MG-680 header comment "all voices: R6-019" pointer in include/midigenesis/analysis/development_detector.h

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006/T007; T003 -> T009 -> T010 -> T008/T011; T012 after all; T013 last.
Parallel: T006/T007 (one file, sequential) can be written while T009/T010 are built.

## Implementation strategy

MVP = US1 (search) + US2 equality; then US3.
