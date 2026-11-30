# Tasks: MG-251 Arrangement template catalog

**Input**: Design documents from `specs/251-mg-251-arrangement-template-catalog/` (spec, plan, research, data-model, contracts, quickstart)
**Tests**: Required (constitution V, test-first). The red build is recorded before the header exists.

## Phase 1: Setup

- [X] T001 Record the before-count (8 historical templates, their missing properties) in specs/251-mg-251-arrangement-template-catalog/research.md (FR-001, SC-001)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/unit/test_arrangement_templates.cpp against contracts/arrangement-templates-api.md: counts (8 historical + >= 100 new), field rules from data-model.md ("1 <= min <= max <= 20", "numerator 2..15; denominator 4 or 8", "nominal quarter-note BPM, 40..200", "1..2048" bars, energy "0..1", ">= 1 role letters") (FR-001)
- [X] T003 Record the red build in .autonomy/evidence/MG-251/red-phase-build.log (constitution V)

## Phase 3: User Story 1 - documented catalog (P1)

- [X] T004 [US1] Add include/midigenesis/generators/arrangement_templates.h (TemplateSection, ArrangementTemplate, catalog/lookup/parse/duration/distance functions) (FR-001)
- [X] T005 [US1] Implement src/generators/arrangement_templates.cpp: section-spec parser with gen.bad_template, historical wrappers via formTemplate(), 100 new templates (song 16, dance 18, jazz 12, classical 16, score 10, ambient 10, folk 8, experimental 10) (FR-001, FR-002, FR-008)
- [X] T006 [US1] Test duration bands (>= 5 each of [1,3), [3,6), [6,10), [10,15), [15,20]), >= 8 metres and >= 20 non-4/4 in tests/unit/test_arrangement_templates.cpp (FR-002)

## Phase 4: User Story 2 - compile, duration, compose (P1)

- [X] T007 [US2] Test every template compiles via planSections (contiguous starts, bar totals, energies) in tests/unit/test_arrangement_templates.cpp (FR-003)
- [X] T008 [US2] Test durations: test formula vs templateMinutes vs TimeMap seconds (<= 1 ms) and inside the declared window (FR-005)
- [X] T009 [US2] Integrate in src/generators/song.cpp: resolve new template ids/aliases as forms with explicit energies; drop a track's notes in sections excluding its role (FR-003, FR-004)
- [X] T010 [US2] Test composing every new template (ambient preset, seed 1, template metre/tempo, humanize off) twice: valid, identical bytes, bars equal, notes only in role-listed sections, < 20 s each (FR-003, FR-004)

## Phase 5: User Story 3 - names and distinctness (P1)

- [X] T011 [US3] Test unique names over ids, aliases and historical names, `[a-z0-9_]+`, alias lookup equals id lookup (FR-006)
- [X] T012 [US3] Independent distance oracle in the test (own edit distance and curve sampling) compared with templateDistance; >= 0.10 for pairs with a new template; print minimum and closest pairs (FR-007)

## Phase 6: User Story 4 - errors and history (P1)

- [X] T013 [US4] Test gen.bad_template for 0 bars, 2049 bars, energy 1.5, unknown role letter, duplicate label, empty spec, missing field; gen.unknown_form for unknown names (FR-008)
- [X] T014 [US4] Test the 8 historical templates are unchanged (frozen section copies in the test) and still listed by formTemplates() (FR-009)

## Phase 7: Polish & cross-cutting

- [X] T015 [P] Write docs/guides/arrangement-templates.md (every id, aliases, metre, tempo, duration, sections) and test that every id and alias appears (FR-010)
- [X] T016 [P] Append the MG-251 provenance section to docs/research/round2-musical-intelligence.md (FR-010)
- [X] T017 Run targeted tests and the Debug suite locally; record measured timings and results in .autonomy/evidence/MG-251/notes.txt (SC-002, SC-005)
- [X] T018 Commit feat(mg-251), run scripts/run-gates.ps1 (8 steps) on a clean tree, commit the evidence (SC-005)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> (T006, T007, T008, T011, T012, T013, T014) ; T009 -> T010 ; all -> T015/T016 -> T017 -> T018.

## Parallel opportunities

T015 and T016 (different files). Test sections share one file and are written sequentially.

## Phase 8: Convergence

- [X] T019 Expose validateArrangementTemplate() in include/midigenesis/generators/arrangement_templates.h and test gen.bad_template for bad metre, tempo, duration window, missing alias, section without roles and >64 sections in tests/unit/test_arrangement_templates.cpp per FR-008 (partial)
