# Tasks: Plan-then-compile versus direct notes and plan format (RP-240; children RP-333, RP-334, RP-335)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-240-plan-vs-direct-notes/`
**Tests**: none (research record); structural checks are in quickstart.md.
Outcome file paths: `docs/lab/paper/findings/RP-240-outcomes.tsv` (OUT), `docs/lab/paper/rules/RP-240-plan-vs-direct-notes.md` (RULES).

## Phase 1: Setup

- [X] T001 Confirm the 38 row_keys and their line numbers in docs/lab/paper/findings/RP-240.tsv match the child mapping in specs/rp-240-plan-vs-direct-notes/spec.md §Scope (RP-333, RP-334, RP-335, outside)

## Phase 2: Foundational

- [X] T002 Confirm the evidence list in specs/rp-240-plan-vs-direct-notes/research.md §1 is current against origin/main (arm list, compiler substream line, smf diff options) and the RC1 result files under C:/GIT/MidiGenesis-out/rc1/offline/

## Phase 3: User Story 1 - every row ends with one outcome (P1)

Goal: OUT has 38 lines with `row_key outcome evidence note`; outcome one of closed, proposed, reopened, owner.
Independent test: quickstart.md steps 1-3.

- [X] T003 [US1] RP-333 rows up to 25: rows 1, 2, 6-10, 13, 14, 16, 19, 21, 23 owner Q-A in docs/lab/paper/findings/RP-240-outcomes.tsv
- [X] T004 [US1] RP-334 and RP-335 rows up to 25: rows 4, 5, 17, 18 owner Q-B; row 25 owner Q-A (LLM extraction, RP-334); rows 15, 22, 24 owner Q-C (RP-335); rows 11, 12 reopened with E02-r2 figures and the C02/manuscript lines; rows 3, 20 closed; then commit rows 1-25 together in docs/lab/paper/findings/RP-240-outcomes.tsv
- [X] T005 [US1] RP-333: write OUT lines for rows 26-30, 33-35, 37 (proposed A for 26, 29, 35; A + C for 28, 34; closed 27, 30, 33, 37), RP-334 row 36 (closed), and outside rows 31 (closed), 32 (reopened, E02-r2), 38 (proposed B); commit in docs/lab/paper/findings/RP-240-outcomes.tsv

## Phase 4: User Story 2 - matched design (P2)

- [X] T006 [US2] RP-333, RP-334, RP-335: confirm specs/rp-240-plan-vs-direct-notes/research.md §2-4 give arms, unit, matched budget (k = 8 and 32), measures, prompt set and cost, and that every owner question in OUT matches §4 text

## Phase 5: User Story 3 - rules file (P2)

- [X] T007 [US3] Write docs/lab/paper/rules/RP-240-plan-vs-direct-notes.md: title, scope line, 5-25 rules with `Why:` and `From:` (child ids or at most 3 row_keys), `Checklist items`, `Prompt guidance`, under 8 KB; commit

## Phase 6: User Story 4 - status (P3)

- [X] T008 [US4] Write specs/rp-240-plan-vs-direct-notes/status.md: counts, asks A-C one line each, owner Q-A..Q-C, each child's outcome against its acceptance line and proposed status, rules path and count, last commit; commit

## Phase 7: Polish

- [X] T009 Run quickstart.md checks 1-5 (text tools only) and record the results in specs/rp-240-plan-vs-direct-notes/status.md

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006 -> T007 -> T008 -> T009. T006 and T007 may run in either order.

## Implementation strategy

MVP is US1 (OUT complete). Then design check, rules, status. One commit per 25 rows or fewer, and after each phase.

## Analyze remediation (2026-12-12)

- I1: row 25 belongs to RP-334 (outcome owner Q-A). D1: T003/T004 split by child, one commit for rows 1-25.

## Phase 8: Convergence

- [ ] T010 Write the last commit sha into specs/rp-240-plan-vs-direct-notes/status.md per US4 (partial)
