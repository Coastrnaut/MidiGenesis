# Tasks: MG-374 Critique revision loop

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/durable-critique.md, quickstart.md
**Tests**: required (test-first).

## Phase 1: Setup

- [X] T001 Register `core.durable_critique_standalone` (tests/CMakeLists.txt, links mg_core, every preset)
- [X] T002 Header include/midigenesis/orchestration/durable_critique.h as in contracts/durable-critique.md plus a red-phase stub src/orchestration/durable_critique.cpp

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/durable_critique_check.cpp: inline MGL fixture (two sections, lead + bass) compiled into a workspace song; loop config with seed 7, maxRounds 3, patience 2, margin 0, flag threshold 0.05
- [X] T004 Build and record the red phase in .autonomy/evidence/MG-374/red-phase.log

## Phase 3: User Story 1 - every round kept (P1)

- [X] T005 [US1] Implement record (de)serialization: events `critique.round` (mg.critique.round/1) and `critique.stopped` (mg.critique.stopped/1) with basis and `aesthetic_judgement: false`; patch blobs (kind patch)
- [X] T006 [US1] Implement DurableCritiqueLoop::run: one MG-219 round per step (seed = base seed + round), transaction applied to a copy, kept rounds stored as cumulative MG-363 candidates before the record, stop record once; `state()`
- [X] T007 [US1] Tests: 3 rounds -> 3 round records numbered 1..3 + 1 stop; each record has metric, bars, before/after values and deltas; rolled-back rounds have no candidate; kept rounds one candidate each; main unchanged; no findings -> stop no_findings with 0 rounds

## Phase 4: User Story 2 - resume without duplicates (P1)

- [X] T008 [US2] Implement resume: first round without a record, last kept candidate (hash verified) else base, patience from trailing rejected records; `orch.critique.base` for another base, `orch.critique.stale` when the base branch head moved; stopped loop returns unchanged
- [X] T009 [US2] Tests: run(maxNewRounds = 1) then run() equals an uninterrupted run on every record field and the final content; candidate count equal; a candidate stored without its round record (simulated crash) is found again, not duplicated; stopped loop unchanged; stale and foreign base refused; read-only refused; a set cancel flag stops the loop with stop reason cancelled and keeps completed rounds

## Phase 5: User Story 3 - cited findings and tools (P1)

- [X] T010 [US3] Implement verifyFindingCitation (MG-216 recompute) and verifyToolCitation (MG-272 localizeMetric)
- [X] T011 [US3] Implement critiqueClientTools: evaluate_metrics {family?}, evaluate_diagnose {metric, max_flagged?}, evaluate_compare {metric?} (strict schemas, additionalProperties false, read-only, `aesthetic_judgement: false`)
- [X] T012 [US3] Tests: every recorded citation verifies; a fabricated value is refused naming the field; a scripted tool-using mock calls the three tools through runToolLoop under an MG-373 SharedBudget (3 tool turns + final = 4 calls charged) and its cited diagnose slice verifies; tool definitions pass the provider schema check and number <= 20

## Phase 6: Polish

- [X] T013 [P] Research note docs/round3/research/mg-374-critique-revision-loop.md and source S744 in the register, Markdown register and research-review inventory
- [X] T014 Release build + ctest (`durable_critique|orchestration_check|candidate_store`), Qt-free core build + ctest; logs in .autonomy/evidence/MG-374/
- [X] T015 Commit the feature set

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish.

## Phase 7: Convergence

- [X] T016 Align the critique.round row of data-model.md with the stored fields (candidate_branch, candidate_revision, candidate_hash, revision_after) per FR-001, FR-002 (partial)
- [X] T017 Record in the evidence README that the read-only refusal of DurableCritiqueLoop::run is a code-path check (an empty read-only memory store cannot host a workspace service) per Spec Edge Cases (partial)
