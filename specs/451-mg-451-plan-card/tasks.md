# Tasks: MG-451 Plan card

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-card.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-451-plan-card.md (S806, S807 new; S310 reused), register the sources and review inventory rows; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.composer_plan_card` (`composer_plan_card_check: OK`) in tests/composer.cmake; mark `test_plan_card_panel` RUN_SERIAL

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/composer/plan_card.h per contracts/plan-card.md ("at most 64 chord bars listed, the rest counted"); stub src/composer/plan_card.cpp
- [X] T004 Write tests/core_standalone/composer_plan_card_check.cpp: fixture plan built as MGL text (title, key D minor, tempo 90 then 120 at bar 9, meter 4/4 then 3/4 from bar 13, sections INTRO 4 / VERSE 8 / CHORUS 8 with energy / BRIDGE 4 / CHORUS2 8 / OUTRO 4, harmony main with a repeat group, harmony chorus, a theme with transforms, a phrase, 5 tracks) - card sections, chord bars (oracle per section with cycling and repeats), themes, tracks equal the plan in order; duration equals the oracle; describeDuration text; advanced round trip for the fixture, every mgl::modelExamples() document and lead composer plans for every genre preset x {60, 200, 600} seconds; no-section plan has no duration; 70-bar section lists 64 chord bars and counts 6; workspace: plan state none -> nullopt, attached plan (MG-328 compilePlan or envelope with plan) -> accepted, detached plan -> detached with reason; store fingerprint (head token, latest checkpoint, event count, drafts, prompt history size) unchanged after planCardForSong and planCardFromBrief; planCardFromBrief refusals (invalid brief, imitation)
- [X] T005 [P] Write tests/gui/test_plan_card_panel.cpp: names; stored plan shown with "accepted" source; preview from a BriefPanel brief shows "preview"; advanced view read-only and equal to mgl::formatText of the plan; revision token, checkpoint count and transport counters unchanged
- [X] T006 Build and record the failing run in .autonomy/evidence/MG-451/red-phase.log

## Phase 3: User Story 1 - plain words (P1)

- [X] T007 [US1] Implement estimatePlanSeconds, describeDuration, buildPlanCard (sections, chords, themes, tracks, key, tempos, meters, lines) in src/composer/plan_card.cpp

## Phase 4: User Story 2 - advanced view equals the plan (P1)

- [X] T008 [US2] advancedText = mgl::formatText(plan) (composer.plan.format on failure); advancedMatches re-parses with mgl::parseText and compares mgl::sameAst and mgl::dumpCanonical

## Phase 5: User Story 3 - looking changes nothing (P1)

- [X] T009 [US3] Implement planCardForSong (read snapshot only) and planCardFromBrief (validateBrief, artist check, orch::planComposition offline); src/gui/plan_card_panel.{h,cpp} (read-only text views, source line, preview and stored buttons, Advanced toggle)

## Phase 6: Polish

- [X] T010 Release build, targeted ctest (core.composer_*, test_*panel, test_quick_start_wizard, MGL suites, governance., docs., research., ux.), core-only build and ctest; logs in .autonomy/evidence/MG-451/; capability rows and UX inventory
- [X] T011 Write .autonomy/evidence/MG-451/README.md

## Dependencies

T001-T002 -> T003 -> T004/T005 -> T006 -> T007 -> T008 -> T009 -> T010-T011.

## Optional real validation

None (offline only).
