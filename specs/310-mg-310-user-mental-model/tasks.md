# Tasks: MG-310 User mental model

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/glossary-format.md
**Tests**: required (test-first; checker plus negative self-test).

## Phase 1: Setup

- [X] T001 Confirm sources S380, S384, S385, S386 are registered with MG-310 in docs/research/sources.json (done in MG-309 setup) and run `python -I scripts/research_check.py`

## Phase 2: User Story 1 - One plain word per idea (P1)

- [X] T002 [US1] Write negative self-test tests/scripts/test_ux_glossary_check.py (missing term, missing field, definition over 40 words, avoided word in definition, unknown related term, avoided word in a quoted label in another ux doc, avoided word in a capability-map discovery path, exempt Today: line and code span not flagged, mapping row with unknown label, workflow with avoided word, workflow with fewer than 3 terms, fewer than 6 workflows)
- [X] T003 [US1] Implement scripts/ux_glossary_check.py per contracts/glossary-format.md
- [X] T004 [US1] Record red-phase log .autonomy/evidence/MG-310/red-phase.log (glossary absent)
- [X] T005 [US1] Write docs/round3/ux/glossary.md: 17 terms plus lock and uncertain ("Label:", "Definition:" at most 40 words, "Not:", "Avoid:", "Related:"), Today's labels table; provider definition covers consent, offline choice and local forwarding (FR-010); lock and uncertain as supporting terms (FR-009)
- [X] T006 [US1] Fix any avoided words reported in docs/round3/ux/capability-map.md and information-architecture.md (labels only)

## Phase 3: User Story 2 - Sample workflows (P1)

- [X] T007 [US2] Write six workflows in docs/round3/ux/glossary.md: first song (newcomer), revise a section (experienced), compare alternatives, recover after a crash, work offline, Claude for one role and local model for another

## Phase 4: User Story 3 - Relationships (P2)

- [X] T008 [US3] Write the relationships section in docs/round3/ux/glossary.md mentioning every required term

## Phase 5: Polish

- [X] T009 [P] Research notes docs/round3/research/user-mental-model.md
- [X] T010 Register `ux.glossary` (PASS_REGULAR_EXPRESSION "0 defects") and `ux.glossary_negative` in tests/round3_ux.cmake
- [X] T011 (Release ctest only; native build skipped per lead speed rule 2026-11-30 for design/doc features) Native verification (configure, Debug/Release build, `ctest -R "^ux\."` Release and core-only); logs in .autonomy/evidence/MG-310/
- [X] T012 Scoped commit for MG-310

## Dependencies

T002 → T003 → T004 → T005 → T006/T007/T008 → T010 → T011 → T012. T009 parallel.

## Phase 6: Convergence

- [X] T013 Scan table label columns (header 'Labels', 'Label', 'States shown' or 'Studio 2.0 label') of every docs/round3/ux/*.md in scripts/ux_glossary_check.py, with a negative case in tests/scripts/test_ux_glossary_check.py per FR-005 (partial)
