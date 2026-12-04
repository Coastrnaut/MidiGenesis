# Tasks: RP-169 CLI scriptability of the Round 6 experiments

**Input**: specs/rp-169-cli-scriptability/ (spec.md, plan.md, research.md, data-model.md, contracts/report-format.md, quickstart.md)
**Tests**: no separate test tasks; the report generator self-checks SC-001..SC-003 and the probe re-run checks SC-005.

## Phase 1: Setup

- [X] T001 Create docs/lab/eng-support/tools/ and out/eng-support/rp169/ (scratch, gitignored)

## Phase 2: Foundational

- [X] T002 Write the offline probe docs/lab/eng-support/tools/rp169_probe.py (refuses provider-like flags; Qt bin on PATH; writes out/eng-support/rp169/probe.json with argv, exit, stdout_json)
- [X] T003 Run the probe twice and confirm identical exit codes (SC-005); record byte identity of generate and mgl compile repeats

## Phase 3: User Story 1 - Step matrix (P1)

**Goal**: one row per (experiment, step kind) with status, evidence, JSON and exit-doc flags. **Independent test**: E07 rows show export/reproduce/compare statuses with probe evidence.

- [X] T004 [US1] Inventory main-only commands from `git show origin/main:src/cli/main.cpp`, `src/cli/mgl_cli.cpp`, `src/cli_ws/ws_cli.cpp`, `src/workspace/commands.cpp` into the capability table of docs/lab/eng-support/tools/rp169_report.py
- [X] T005 [US1] Encode the capability table (status pin|main|missing|runner; evidence = probe step with exit 0 or main source file; json; exit_doc; studio_form) in docs/lab/eng-support/tools/rp169_report.py
- [X] T006 [US1] Encode the 42-experiment step decomposition (kinds load|generate|mgl|replay|metrics|instrument|export|compare|record; "every experiment has >= 3 steps") in docs/lab/eng-support/tools/rp169_report.py

## Phase 4: User Story 2 - Minimal contract (P1)

**Goal**: contract rows for every missing/main capability with R6 ids. **Independent test**: every missing step points to a contract row naming R6 ids or `uncovered`.

- [X] T007 [US2] Scan prompts.md feature blocks for `studio <verb> [sub]` names into out/eng-support/rp169/cmd_owners.json (in rp169_report.py)
- [X] T008 [US2] Write the contract (envelope, exit codes, determinism flags, command rows) and map rows to R6 ids in docs/lab/eng-support/tools/rp169_report.py

## Phase 5: User Story 3 - Uncovered gaps (P2)

- [X] T009 [US3] Rank uncovered capabilities by experiments blocked in docs/lab/eng-support/cli-scriptability.md (generated)

## Phase 6: Polish

- [X] T010 Generate docs/lab/eng-support/cli-scriptability.md with self-checks (42 experiments; pin evidence exit 0; contract coverage) and the summary under 500 words
- [X] T011 Write specs/rp-169-cli-scriptability/status.md; confirm 0 unticked checklist items and no file outside the allowed outputs changed (`git status --short`)

## Dependencies

T001 → T002 → T003 → T004..T006 → T007..T008 → T009 → T010 → T011. US1 and US2 share rp169_report.py, so they run in sequence (no [P]).

## Implementation strategy

MVP = US1 (step matrix); US2 and US3 follow in the same generator.

## Phase 7: Convergence

- [X] T012 Add per-step evidence (command -> exit for pin capabilities, source file for main), JSON and exit-codes-documented columns to the step matrix in docs/lab/eng-support/tools/rp169_report.py per FR-004 (partial)
