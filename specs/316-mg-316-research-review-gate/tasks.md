# Tasks: MG-316 Research review gate

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/research-review-check.md, quickstart.md
**Tests**: required (constitution V: red-phase log before implementation; negative suite per rule).

## Phase 1: Setup

- [X] T001 Merge main into the worktree (pick up S310-S344) and inventory every Round 3 source in docs/research/sources.json (IDs >= S300) into a scratch list
- [X] T002 Extract the 13 section-3 table rows and their URLs from autocreator.md and match each against the inventory

## Phase 2: Foundational (checker, test-first)

- [X] T003 Write scripts/research_review_check.py per contracts/research-review-check.md (rules count, fields, cocreation, plan-source, decision, sections, clearance, inventory; "Owners" must be "MG-### in MG-302..MG-581"; decision IDs `D-<section><nn>` with section 3..6)
- [X] T004 Write tests/scripts/test_research_review_check.py: one temp-copy mutation per rule, each must fail with its rule name
- [X] T005 Run the checker before the review exists and save .autonomy/evidence/MG-316/red-phase.log

## Phase 3: User Story 2 - register meets thresholds (P1)

**Independent test**: checker counts >=40 verified Round 3 sources, >=5 co-creation studies, 13/13 plan sources.

- [X] T006 [US2] Read-only fetch and add missing section-3 sources and additional primary co-creation studies as S450-S469 in docs/research/sources.json (all required fields, informs incl. MG-316, feature_map entry MG-316)
- [X] T007 [US2] Retry the Logic Pro page (S322 gap); record the real verification level and, if available, add a readable Apple page
- [X] T008 [US2] Render the new rows in docs/research/source-register.md and run python -I scripts/research_check.py

## Phase 4: User Story 1 - decision map (P1)

**Independent test**: every decision row has existing sources, a hypothesis and Round 3 owners; D-301..D-313 present; sections 3-6 covered.

- [X] T009 [US1] Write docs/round3/research/research-review.md: scope, source inventory table, URL equivalences, co-creation study table
- [X] T010 [US1] Write the decision map (plan sections 3, 4, 5, 6) in docs/round3/research/research-review.md
- [X] T011 [US1] Write limitations and contradicting-evidence sections in docs/round3/research/research-review.md

## Phase 5: User Story 3 - independent review (P2)

- [X] T012 [US3] Review other agents' Round 3 entries (S300-S303, S310-S344, S380-S398, S400-S406) for overclaims; record findings table in docs/round3/research/research-review.md and correct factual defects only

## Phase 6: Polish

- [X] T013 Register research.review_gate and research.review_gate_negative in tests/round3_research.cmake and include it from tests/CMakeLists.txt
- [ ] T014 Configure and build Release once (-j 16), run ctest -R "^(research|governance|docs)\." (-j 16) and save logs and summary.md under .autonomy/evidence/MG-316/
- [ ] T015 Commit the feature in one scoped commit (no attribution trailers)

## Dependencies

T001-T002 -> T003-T005 -> US2 (T006-T008) and US1 (T009-T011) -> US3 (T012) -> T013-T015. T003 and T004 can be
written in parallel [different files].

## Implementation strategy

MVP = US2 + US1 (the gate); US3 completes the independent review.
