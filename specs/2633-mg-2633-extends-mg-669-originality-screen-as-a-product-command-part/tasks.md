# Tasks: Inner-voice location in the screen (MG-2633 AC-1)

**Input**: specs/2633-mg-2633-extends-mg-669-originality-screen-as-a-product-command-part/ (plan.md, spec.md, contracts/voice-locations.md)

## Phase 1: Setup

- [X] T001 Add `kScreenMaxVoiceLocations = 64` to include/midigenesis/analysis/originality_screen.h

## Phase 2: Foundational

(none)

## Phase 3: User Story 1 - locate the inner voice (P1)

**Independent Test**: `ctest -R "^backlog\.r8_360\.ac01$"`.

- [X] T002 [US1] Voice-line run locator in src/analysis/originality_screen.cpp (anonymous namespace): 6-note interval windows of each reference voice line indexed, song lines extended to the longest exact run; longest per voice pair, earliest song position on ties
- [X] T003 [US1] In the all_voice branch of originalityScreenJson (src/analysis/originality_screen.cpp): `voice_locations` {tolerance, entries (ordered by source, notes desc, song track, song voice, reference track, reference voice; at most 64), dropped}; each representation entry gets `located` and, when false, `located_reason`
- [X] T004 [US1] New case `inner_voice_locate` in tests/core_standalone/screen_modes_check.cpp: planted pad middle voice located (PAD top2 or the line's label, REF top1, bars), unrelated reference not located, top report has no voice_locations, rerun identical
- [X] T005 [US1] Register `backlog.r8_360.ac01` in tests/screen_modes_core.cmake

## Phase 4: Polish

- [X] T006 Dropped-list row for backlog.r8_360.ac01 in tests/governance/gate_core_step/core-step-dropped-tests.tsv (outside the core filter)
- [X] T007 Build mg_core_tests; run backlog.r8_360.ac01 and core.screen_ (regression of MG-1241..1245)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007.
