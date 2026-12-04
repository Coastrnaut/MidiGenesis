# Tasks: RP-167 Process friction

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/rp167-data.schema.md, quickstart.md
**Tests**: the self-check script `rp167_check.py` (SC-001, SC-002) and a reproducibility re-run (SC-003).

## Phase 1: Setup

- [X] T001 Create output folders docs/lab/eng-support/ and docs/lab/eng-support/tools/ (only rp167_* files are ours; other eng-support files belong to sibling features)

## Phase 2: Foundational

- [X] T002 Implement git helpers, ledger snapshot loader (all commits touching .autonomy/ledger.json, oldest first, via `git show <hash>:.autonomy/ledger.json`) and the engineering/research commit filter in docs/lab/eng-support/tools/rp167_mine.py
- [X] T003 Implement per-feature transition extraction (state, attempts, source_revision per snapshot; reopen = pass to non-pass) in docs/lab/eng-support/tools/rp167_mine.py

## Phase 3: User Story 1 - Top time sinks with evidence (P1)

**Independent test**: the miner JSON has every section of the contract; the report lists five ranked sinks with references.

- [X] T004 [US1] Attempts distribution and multi-attempt Round 3-5 list with ledger commits in docs/lab/eng-support/tools/rp167_mine.py
- [X] T005 [US1] Start-to-pass durations with start source (started_utc, first non-pending snapshot, first spec commit) and median/p90 by round in docs/lab/eng-support/tools/rp167_mine.py
- [X] T006 [US1] Merge replay with `git merge-tree --write-tree --name-only --no-messages` per two-parent merge; conflict file ranking with example hashes in docs/lab/eng-support/tools/rp167_mine.py
- [X] T007 [US1] Rework commit classes (merges, main-into-branch merges, re-pin, re-gate, revert, fix after merge, checklist-review commits) with example hashes in docs/lab/eng-support/tools/rp167_mine.py
- [X] T008 [US1] Run the miner on the pinned origin/main revision, writing docs/lab/eng-support/rp167-data.json; run twice and compare bytes
- [X] T009 [US1] Write sections Method, Attempts, Durations, Reopens, Conflicts, Rework commits and Top 5 time sinks in docs/lab/eng-support/process-friction.md

## Phase 4: User Story 3 - Second-gate causes (P2)

**Independent test**: cause totals equal the number of classified features.

- [X] T010 [US3] Cause classifier (ledger notes/divergence first, then commits naming the feature between first and last pass; precedence per spec Clarifications; batch events) in docs/lab/eng-support/tools/rp167_mine.py
- [X] T011 [US3] Second-gate table by cause with per-feature references in docs/lab/eng-support/process-friction.md

## Phase 5: User Story 2 - Process proposals (P1, depends on US1 and US3 counts)

- [X] T012 [US2] Write at least 5 proposals (Targets, Change, Acceptance criteria, Expected effect with baseline count) in docs/lab/eng-support/process-friction.md

## Phase 6: Polish

- [X] T013 Implement docs/lab/eng-support/tools/rp167_check.py (every line with a digit in tables/bullets of the findings sections carries a hash of 7+ hex or an MG/RP ID; cause totals add up; proposals have four fields) and run it to 0 errors
- [X] T014 Quality scan of outputs (no AI attribution, no forbidden terms) and write specs/rp-167-process-friction/status.md

## Dependencies

T001 → T002 → T003 → (T004, T005, T006, T007, T010) → T008 → (T009, T011) → T012 → T013 → T014. T006 and T007 touch the same file as T004, so they run in sequence in practice; MVP = US1.
