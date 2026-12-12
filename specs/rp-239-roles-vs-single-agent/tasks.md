# Tasks: RP-239 Role agents versus a budget-matched single agent (children RP-331, RP-332)

**Input**: specs/rp-239-roles-vs-single-agent/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)

Outputs: O = docs/lab/paper/findings/RP-239-outcomes.tsv (off main); R = docs/lab/paper/rules/RP-239-roles-vs-single-agent.md
(to main); S = specs/rp-239-roles-vs-single-agent/status.md. Tests are the quickstart checks (no product tests).

## Phase 1: Setup

- [X] T001 (RP-331, RP-332) Map each of the 42 findings rows of docs/lab/paper/findings/RP-239.tsv to its child (RP-331, RP-332 or dropped) using the `findings` lists of RP-331 and RP-332 in main's docs/lab/paper/ledger.json; record the map in research.md section R7

## Phase 2: Foundational

- [X] T002 (RP-331, RP-332) Write the header of O: `row_key	outcome	evidence	note` (tab-separated); outcome in {closed, proposed, reopened, owner}; evidence non-empty; note starts with the child id

## Phase 3: User Story 1 - every row has one outcome (P1)

Goal: 42 lines in O, keys matching the findings table. Independent test: quickstart steps 1-3.

- [X] T003 [US1] (RP-331) Write outcome lines for findings rows 1-25 of RP-239.tsv in O (RP-331 matched-run rows owner Q1/Q2 or proposed; RP-332 rows in this range per T005); commit
- [X] T004 [US1] (RP-331) Write outcome lines for findings rows 26-42 in O, including the Codex rows (closed when they only ask "is it a product ask?", owner when they carry a run design) and the dropped row R-IDEA-31215 (closed, note "dropped"); commit
- [X] T005 [US1] (RP-332) For the 7 RP-332 rows, close with code evidence: reviewer decisions are rule-based (src/orchestration/role.cpp:231-236, include/midigenesis/orchestration/coordinator.h:97), budget drops logged (src/orchestration/coordinator.cpp:581-592), budget split is remaining-call fair share with a per-role cap (coordinator.cpp:462, 480-492; coordinator.h:57-60); state that a measured per-role rate needs a run (owner Q1 run log)

## Phase 4: User Story 2 - engineering asks (P2)

Goal: proposed rows name file:line, change, offline acceptance test. Independent test: each proposed line has all three.

- [X] T006 [US2] (RP-331) Ask A in O (row R-IDEA-4131): a single-agent arm option for the session coordinator (src/orchestration/coordinator.cpp:455-492) that runs the same role split as one provider loop under the same session limits; acceptance by a mock-provider test
- [X] T007 [US2] (RP-331) Ask B in O (row R-IDEA-31678): an offline uncoordinated-roles arm (plan dropped, roles on independent seeds or briefs) with the arm recorded in the run log; acceptance by an offline test

## Phase 5: User Story 3 - owner questions (P3)

- [X] T008 [US3] (RP-331) Write owner questions Q1 (paid matched Claude run, arms A/B/C, cap) and Q2 (local Qwen copy, LM Studio time) in S, each naming the rows it settles

## Phase 6: Polish

- [X] T009 (RP-331, RP-332) Write R: 5-25 numbered imperative rules with Why: and From:, Checklist items, Prompt guidance; under 8 KB; no row tables; no quote over 15 words
- [X] T010 (RP-331, RP-332) Write S: counts (sum 42), asks, owner questions, rules path and count, proposed ledger status per child against its acceptance line, last commit
- [X] T011 (RP-331, RP-332) Run quickstart checks 1-5 and fix any failure; commit locally on research/rp-239 (no push: branch-cap rule, 2026-12-12)

## Dependencies

T001 → T002 → T003/T004/T005 → T006/T007 → T008 → T009 → T010 → T011. US2 and US3 depend on US1 lines existing.

## Parallel

T006 and T007 touch different rows and can be written together; T009 can be drafted beside T008.

## Strategy

MVP is US1 (every row has an outcome). Asks and owner questions follow; rules and status close the record.

## Phase 7: Convergence

- [ ] T012 Name the last commit sha in specs/rp-239-roles-vs-single-agent/status.md instead of a git log pointer per FR-008 (partial)
