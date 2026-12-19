# Tasks: Local-key cadences, three-voice counterpoint review and distinct voicing modes (MG-2035)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/harmony-create.md
**Tests**: requested by the ledger acceptance (three backlog.cap_0453 tests).

## Phase 1: Setup

- [x] T001 Register program harmony_create_check and tests backlog.cap_0453.ac01_apply_local_key_cadence_check (case local_key), backlog.cap_0453.ac02_extend_counterpoint_review_three_voi (case three_voice) and backlog.cap_0453.ac03_realize_chord_voicing_mode_note (case voicing) in tests/adherence.cmake

## Phase 2: User Story 1 - local-key cadence (P1)

- [x] T002 [US1] Case local_key in tests/core_standalone/harmony_create_check.cpp: C song with a G section closing D7-G (G on top) gives PAC in G major with key source local_estimate; MG-1985 reading unchanged and not PAC in G; a sectionless song gives 8-bar windows; a tied section falls back
- [x] T003 [US1] Declare sectionCadencesLocalKey in include/midigenesis/analysis/section_cadence.h and implement it in src/analysis/section_cadence.cpp (key choice order: key change, local estimate defined and untied, MG-1985 choice)

## Phase 3: User Story 2 - three-voice counterpoint review (P2)

- [x] T004 [US2] Case three_voice in tests/core_standalone/harmony_create_check.cpp: fifths in each of the three voice pairs are reported once with the right pair id; a four-note chord track keeps cp.texture
- [x] T005 [US2] splitThreeVoices and the three pairs in src/orchestration/specialists/counterpoint_specialist.cpp
- [x] T006 [US2] Update twoVoiceSplit in tests/unit/test_orch_counterpoint.cpp: CH (3-note chord) is now reviewed as three pairs; the cp.texture check uses a 4-note chord

## Phase 4: User Story 3 - distinct voicing modes (P3)

- [x] T007 [US3] Case voicing in tests/core_standalone/harmony_create_check.cpp: a triad in close, open, drop2, drop3, spread gives five pairwise different note sets through MGL VOICING and voiceChord; drop3 on a four-note chord unchanged; no no-effect warning
- [x] T008 [US3] Drop 2 and 3 on three voices in src/mgl/directives.cpp (voicingShape) and src/mgl/harmony.cpp (voiceChord), with a version-change comment

## Phase 5: Polish

- [x] T009 Build mg_core_tests and mg_qt_tests; run the quickstart regexes; refresh any golden that uses DROP3 on triads and record it

## Dependencies

T001 first; the three stories are independent (disjoint files); T009 last.

## Implementation strategy

MVP is US1; US2 and US3 complete the acceptance.
