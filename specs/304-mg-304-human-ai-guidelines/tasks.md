# Tasks: MG-304 Human-AI guidelines

**Input**: specs/304-mg-304-human-ai-guidelines/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required (constitution V, test-first); red log before implementation.

## Phase 1: Setup

- [X] T001 Create evidence folder .autonomy/evidence/MG-304/ and docs/round3/research/

## Phase 2: Foundational (shared register and checker)

- [X] T002 Add Round 3 cases to tests/scripts/test_research_check.py: an informs entry MG-304 is accepted, MG-582 is rejected, category "hci" accepted
- [X] T003 Write negative self-test tests/scripts/test_round3_research_check.py (temp-copy root; seeded defects: missing guideline row, blank cell, unknown source ID, source lacking MG-304 in informs, source missing Round 3 field "method", feature ID MG-999, "partially present (baseline)" without an existing path, missing Evidence status marker, observed-evidence phrase "our users preferred")
- [X] T004 Run T002/T003 before implementation and save the failing output to .autonomy/evidence/MG-304/red.log
- [X] T005 Extend scripts/research_check.py: ROUND3 informs IDs MG-302..MG-581 accepted (feature_map coverage unchanged at MG-137..MG-301), categories hci, accessibility, daw-practice
- [X] T006 Implement scripts/round3_research_check.py per contracts/round3-research-check.md (common rules + MG-304 profile: "ID G1..G18 each exactly once"; "Phase must match G1-2 Initially, G3-6 During interaction, G7-11 When wrong, G12-18 Over time"; "Test prefixed Automated: or Owner walkthrough:"; "Features MG-302..MG-581"; "Status planned or partially present (baseline)"; "Sources include S310 and S311")

## Phase 3: User Story 1 - trace every guideline (P1) MVP

**Independent test**: `python -I scripts/round3_research_check.py --feature MG-304` reports 18/18.

- [X] T007 [US1] Write docs/round3/research/human-ai-guidelines.md: Scope and non-goals, Sources, Method, Traceability matrix (G1..G18), Trade-offs, Limitations, Evidence status
- [X] T008 [US1] Ground "partially present (baseline)" rows in existing repository paths (verify each path exists)

## Phase 4: User Story 2 - provenance (P2)

**Independent test**: research_check and the MG-304 profile pass; every cited source lists MG-304.

- [X] T009 [P] [US2] Add S310 (Amershi et al. CHI 2019), S311 (HAX Toolkit Design Library guideline entries), S312 (HAX Toolkit guidelines/components pages) to docs/research/sources.json with method, alternatives, test, informs MG-304
- [X] T010 [P] [US2] Add the Round 3 section and S310..S312 entries to docs/research/source-register.md

## Phase 5: User Story 3 - no fabricated evidence (P3)

**Independent test**: the self-test's observed-evidence and missing-marker cases fail the checker.

- [X] T011 [US3] Add Evidence status section with the marker sentence and owner-walkthrough labelling in docs/round3/research/human-ai-guidelines.md

## Phase 6: Polish and verification

- [X] T012 Register CTest research.round3_mg304 and research.round3_negative in tests/CMakeLists.txt with PASS_REGULAR_EXPRESSION
- [x] T013 Run cmake --preset windows-msvc, Debug and Release builds, ctest -R "research" (Release), core-only configure/build/targeted ctest; save logs to .autonomy/evidence/MG-304/
- [x] T014 Write .autonomy/evidence/MG-304/notes.txt (what ran, sources, honesty notes) and commit scoped to MG-304

## Optional real validation (not automated, not claimed)

- Owner walkthrough of the "Owner walkthrough:" tests in the matrix once the owning features exist.

## Dependencies

T001 -> T002,T003 -> T004 -> T005,T006 -> T007..T011 -> T012 -> T013 -> T014. T009 and T010 parallel.
MVP: Phases 1-3.

- Lead verification 2026-11-30: closing run/commit tasks confirmed done (feature commit present; logs under .autonomy/evidence/MG-304/); Debug build skipped per owner speed rules, compiled by the lead gate.
