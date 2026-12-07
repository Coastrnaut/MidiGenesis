# Tasks: MG-928 paraphrase-audit, plan-fields, theory key --batch

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/validity-commands-cli.md
**Tests**: required (named CTests of the acceptance).

## Phase 1: Setup

- [x] T001 Produce the Python goldens with `python -I` on D/P inputs (mentions and audit problems of the planted cases, plan fields and compare blocks of the hand-built plans, e52 `correct` on the batch fixtures) into tests/r7/validity_sets/fixtures/mg928/

## Phase 2: Foundational

- [x] T002 [P] Port the MG-713 mentions scanner, audit and set hash in include/midigenesis/analysis/paraphrase_audit.h and src/analysis/paraphrase_audit.cpp
- [x] T003 [P] Port the MG-716 plan fields and compare in include/midigenesis/analysis/plan_fields.h and src/analysis/plan_fields.cpp

## Phase 3: User Story 1 - Audit the frozen paraphrase set (P1)

- [x] T004 [US1] Add `validity paraphrase-audit` (params briefs, sidecars, paraphrases; exits 0,2,3,4; outcome clean|problems) in src/cli/studio_validity_sets.cpp
- [x] T005 [US1] core.r7_paraphrase_audit mode in tests/r7/validity_sets/paraphrase_plan_key_check.cpp (committed set 0 problems, set hash equal, 5 planted cases with the Python text, planted file hash)
- [x] T006 [US1] cli.r7_paraphrase_audit in tests/r7/validity_sets/paraphrase_audit_cli.cmake (clean on the committed set, problems on a planted copy, exit 3 missing dir, no absolute path)

## Phase 4: User Story 2 - Plan fields (P1)

- [x] T007 [US2] Add `validity plan-fields` (params a, b, genre_a, genre_b, targets, text, probe, genre_probe, announced; outcome agree|differ) in src/cli/studio_validity_sets.cpp
- [x] T008 [US2] core.r7_plan_fields mode in tests/r7/validity_sets/paraphrase_plan_key_check.cpp (fields and compare blocks equal the Python goldens)

## Phase 5: User Story 3 - Key batch (P2)

- [x] T009 [US3] Add `--batch --inputs --estimator` to `theory key` (song-optional row, `as` refused first, in-process single calls, rows and counts) in src/cli/studio_theory.cpp and the option mapping in src/cli/studio_core.cpp
- [x] T010 [US3] core.r7_key_batch mode in tests/r7/validity_sets/paraphrase_plan_key_check.cpp (rows equal single in-process calls on dev key passages for kk and temperley; as refused; missing file row error; hits equal the e52 rule goldens)
- [x] T011 [US3] cli.r7_key_batch in tests/r7/validity_sets/key_batch_cli.cmake (batch through midigenesis_ws equals single calls; exit 2 for as; theory key without song still studio.usage.song)

## Phase 6: Polish

- [x] T012 Register the tests in tests/r7/validity_sets/validity_sets.cmake
- [x] T013 Regenerate docs/lab/reference/cli/command-catalog.md and the scripts/experiments/studio.py api block (goldens_update catalogs)
- [x] T014 Write specs/928-mg-928-studio-validity-paraphrase-audit/equivalence.md (inputs and classes, old/new per case, path-map row proposals)
- [x] T015 Build and run the named CTests plus governance/docs and catalog parity tests through the build token

## Dependencies

T001 -> T005, T008, T010; T002 -> T004 -> T005, T006; T003 -> T007 -> T008; T009 -> T010, T011; all -> T013..T015.
US1, US2, US3 are independent after Phase 2. MVP: US1.
