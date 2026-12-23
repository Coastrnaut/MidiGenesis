# Tasks: Intentional same-register blend (MG-2396)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/register-blend.md, quickstart.md
**Tests**: requested (FR-009): one check program with an oracle and three planted diagnoses.

## Phase 1: Setup

- [X] T001 Declare `BlendDeclaration` (trackA, trackB "exact track names, distinct"; firstBar, lastBar optional "1 <= first <= last"), `blendDeclarationsFromJson` and `registerBlendDiagnosis` in include/midigenesis/orchestration/register_blend.h

## Phase 2: Foundational

- [X] T002 Implement `blendDeclarationsFromJson` (`{"tracks":[a,b],"bars":[first,last]?}`; orch.blend.malformed, orch.blend.bars) in src/orchestration/register_blend.cpp

## Phase 3: User Story 1 - declared blend (P1)

- [X] T003 [US1] Implement collision finding with the metric's rule (pitched = not Drums/Percussion, |dp| <= 2, time overlap), bar = later note start, grouping per pair and bar, blend coverage (both tracks either order, bars inclusive, first declaration named), track validation (orch.blend.track unknown/unpitched/ambiguous, orch.blend.pair) in src/orchestration/register_blend.cpp
- [X] T004 [US1] Oracle fixtures US1-1..5 in tests/core_standalone/register_blend_check.cpp

## Phase 4: User Story 2 - old route (P1)

- [X] T005 [US2] JSON (schema, collisions, blends, involved_notes, findings, lines) and text lines in src/orchestration/register_blend.cpp
- [X] T006 [US2] No-declaration fixture comparing involved_notes with the `arrangement.register_collisions` detail from computeMetrics, metric value unchanged, song unchanged, in tests/core_standalone/register_blend_check.cpp

## Phase 5: User Story 3 - rejections (P1)

- [X] T007 [US3] Planted declarations_ignored, outside_bars, third_track judged by the same oracle; refusal fixtures, in tests/core_standalone/register_blend_check.cpp

## Phase 6: Polish

- [X] T008 Register `orchestration.register_blend` in tests/core/CMakeLists.txt and add the sorted dropped-test row in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T009 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (check: 0 defects)
- [X] T010 Build mg_core_tests and run `^orchestration\.register_blend$` and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003 -> T005; tests T004, T006, T007 share one file (sequential); T008 -> T009 -> T010.

## Implementation strategy

MVP = US1; US2 and US3 complete AC-1.
