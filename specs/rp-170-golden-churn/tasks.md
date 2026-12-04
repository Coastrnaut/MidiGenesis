---
description: "Tasks for RP-170 golden and fixture churn study"
---

# Tasks: RP-170 Golden and fixture churn study

**Input**: Design documents from `specs/rp-170-golden-churn/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/output-schema.md

## Phase 1: Setup

- [X] T001 Create directory docs/lab/eng-support/tools/ and scratch dir out/rp170/ (gitignored)

## Phase 2: Foundational

- [X] T002 Implement history extraction (non-merge commits of the last 2000 on origin/main, numstat + name-status, subject/body, parents) and round labelling (MG id ranges; commits without an MG id inherit the nearest earlier labelled commit) in docs/lab/eng-support/tools/rp170_golden_churn.py
- [X] T003 Implement fixture classification in docs/lab/eng-support/tools/rp170_golden_churn.py: classes in order fixtures_dir, oracle_json, sha256, regression_library, corpus_json, hash_only_test (16+ hex digit literals; every changed line pairs after masking); only status M counts

## Phase 3: User Story 1 - Quantify re-pin churn (P1)

**Independent test**: per-file table matches `git log --diff-filter=M` counts for three files.

- [X] T004 [US1] Emit `per_file`, `class_totals`, `lines_per_repin` (median, p90, total) and `separate_repin_commits` in docs/lab/eng-support/tools/rp170_golden_churn.py per contracts/output-schema.md
- [X] T005 [US1] Emit `message_repin_commits` using the FR-004 phrase list in docs/lab/eng-support/tools/rp170_golden_churn.py
- [X] T006 [US1] Run the script twice to out/rp170/golden-churn.json and out/rp170/golden-churn-2.json and confirm byte-identical output (FR-014); spot check three files by hand (SC-002)

## Phase 4: User Story 2 - Causes and timing (P2)

**Independent test**: branch fraction shows numerator/denominator; post-failed-gate list has shas.

- [X] T007 [US2] Implement trigger attribution (same commit, else nearest preceding non-fixture commit on the feature branch, else first-parent order) and `triggers` aggregation in docs/lab/eng-support/tools/rp170_golden_churn.py
- [X] T008 [US2] Implement `branches` (second parents of merges; rev-list M^2 ^M^1) and `post_failed_gate` (message rule, 5-commit look-back) in docs/lab/eng-support/tools/rp170_golden_churn.py

## Phase 5: User Story 3 - Assertion kinds and proposals (P3)

**Independent test**: 10 owning tests classified; >=4 proposals each with >=2 acceptance criteria; keep-exact list named.

- [X] T009 [US3] Find and read the owning test of each top-10 churner under tests/; record path and assertion kind (exact > tolerance > property) for docs/lab/eng-support/golden-churn.md
- [X] T010 [US3] Search docs/lab/paper for determinism/hash/byte-identical claims and cited fixtures; derive the keep-exact list
- [X] T011 [US3] Write docs/lab/eng-support/golden-churn.md: window, top-15 table, totals, triggers, branch fraction, post-failed-gate list, assertion-kind table, time-cost formula, >=4 proposals with acceptance criteria, keep-exact list, limitations

## Phase 6: Polish

- [X] T012 Write specs/rp-170-golden-churn/status.md and confirm 0 unticked checklist items; confirm git status shows only allowed paths

## Dependencies

T001 → T002 → T003 → US1 (T004-T006) → US2 (T007-T008) → US3 (T009-T011) → T012. T009 and T010 can run in parallel once T004 output exists.

## Implementation Strategy

MVP is US1 (counts table). US2 and US3 add causes and proposals; all are needed for the report.

## Phase 7: Convergence

- [X] T013 Align specs/rp-170-golden-churn/contracts/output-schema.md and quickstart.md with the keys the script emits and the `--ref` pin per plan: contracts (partial)
