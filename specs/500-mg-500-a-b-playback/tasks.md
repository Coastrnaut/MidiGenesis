# Tasks: MG-500 A/B playback

**Input**: Design documents from `specs/500-mg-500-a-b-playback/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ab-playback.md

Tests are required (constitution V). Real-validation (owner-pending, never claimed by tests): listening on speakers and
on a hardware synthesizer.

## Phase 1: Setup

- [X] T001 Register `core.ab_audition` in tests/candidate_comparison.cmake and mark test_ab_audition RUN_SERIAL (it drives a transport)
- [X] T002 [P] Register source S883 and write docs/round3/research/mg-500-a-b-playback.md

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/export/ab_audition.h (AbSide, AbPair with keys `ab|A|<idA>|<mix>` / `ab|B|<idB>|<mix>`, prepareAbPair, AbSwitch, planAbSwitch) with stubs in src/export/ab_audition.cpp

## Phase 3: User Story 2 - Only the notes differ (P1, foundation of US1)

- [X] T004 [US2] Write tests/core_standalone/ab_audition_check.cpp: alignment matrix with exact report lines (program, volume, pan, channel, mute), track only in B, shared preview mix, inputs untouched, key determinism and sensitivity, switch mapping across tempo maps, clamping (FR-002, FR-003, FR-004) and record the red log in .autonomy/evidence/MG-500/red-phase.log
- [X] T005 [US2] Implement src/export/ab_audition.cpp

## Phase 4: User Story 1 - Hear A and B at the same place (P1)

- [X] T006 [US1] Write tests/gui/test_ab_audition.cpp switch slot: preemption of the song owner once; same position and play state after switches; Stopped before Played and no Preempted between sides; cache reuse with identical PCM fingerprint (FR-001, FR-004, SC-001..003)
- [X] T007 [US1] Implement src/gui/ab_audition_controller.{h,cpp} over qt::TransportService (owner candidate_audition, labels A/B)

## Phase 5: User Story 3 - Never hear stale audio (P1)

- [X] T008 [US3] Extend test_ab_audition.cpp: invalidate -> stale, play and switch refused (ab.stale), transport stale; reload works; external slot on MockMidiOutputPort with a MOCK clock: safe reset first after a switch, only B note-ons after it, nothing left sounding (FR-005, FR-006, SC-004, SC-005)
- [X] T009 [US3] Implement invalidate and the external output path in the controller

## Phase 6: User Story 4 - Keyboard and words (P2)

- [X] T010 [US4] Extend test_ab_audition.cpp panel slot (naming defects none, replaced settings text, Ctrl+T, Space on the toggle) and implement src/gui/ab_audition_panel.{h,cpp}; add the controls to docs/round3/ux/capability-map.md

## Phase 7: Polish

- [X] T011 Build Release targets and the Qt-free core (Release preset); targeted ctest plus transport regressions (test_transport_service, test_transport_cache, test_transport_state, test_midi_output); logs and README in .autonomy/evidence/MG-500/ with LOGICAL/ACTUAL/MOCK labels
- [X] T012 Run python -I scripts/research_check.py, python -I scripts/ux_capability_check.py and ctest -R "^(governance|docs)\."; commit

## Dependencies

Setup -> Foundational -> US2 -> US1 -> US3 -> US4.

## Implementation strategy

MVP = US2 + US1 (fair, position-keeping switch); US3 closes the acceptance; US4 adds the panel.

## Phase 8: Convergence

- [X] T013 Extend tests/gui/test_ab_audition.cpp: the song owner is preempted exactly once when the A/B audition loads, and switching to the active side changes nothing (no event, no render) per Spec Edge Cases (partial)
