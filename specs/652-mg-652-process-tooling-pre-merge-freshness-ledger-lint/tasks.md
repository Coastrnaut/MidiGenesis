# Tasks: Process tooling: pre-merge freshness, ledger lint, per-area test lists, spec freeze (MG-652)

**Input**: Design documents from `specs/652-mg-652-process-tooling-pre-merge-freshness-ledger-lint/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: required (constitution V, preamble S5). Each test task is written first and fails before the implementation it guards.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create tests/r6/process/ with the planted-repository helper tests/r6/process/planted.py (temporary git repo, commit files, write a ledger, create branches; stdlib only)
- [X] T002 Register the six named tests in tests/governance/CMakeLists.txt (governance.r6_premerge_freshness, governance.r6_ledger_lint, governance.r6_test_lists_per_area, governance.r6_generated_files_regenerated, governance.r6_merge_order, governance.r6_spec_frozen_at_gate; `python -I`, inside `if(Python3_FOUND)`) and include it from tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Create scripts/premerge_check.py skeleton: argument parsing for `check`, `order`, `frozen`; git helpers (`--repo`), ledger loading from a ref or file, finding printing, exit codes 0/1/2 (contracts/cli.md)

## Phase 3: User Story 1 - Refuse stale evidence and open checklist items before merge (P1)

**Goal**: `premerge_check.py check` refuses `STALE` and `UNTICKED`, passes a clean branch in under 10 s; slot release runs it.
**Independent Test**: governance.r6_premerge_freshness

- [X] T004 [US1] Write tests/r6/process/test_premerge_freshness.py: replay `--branch d119dc5bfe^ --base 8c9fb5a5^` exits 1 naming `STALE MG-202 ... spec.md` (skipped only when the commits are absent); planted unticked checklist exits 1 with `UNTICKED`; planted clean branch exits 0 in under 10 s; repository HEAD vs main exits 0 in under 10 s; unknown ref exits 2; planted slot where `agent_slot.ps1 -Check` exits non-zero and `-Release` refuses (static check that -Release calls the check when PowerShell is unavailable); valid wording note accepted
- [X] T005 [US1] Implement scope (changed spec dirs from merge base, `--feature`, `--from` 644, `--all`) and the batched blob comparison (`git cat-file --batch-check`) with wording-note acceptance in scripts/premerge_check.py
- [X] T006 [US1] Implement the open-item scan (`^\s*- \[ \]`) over changed checklists and `--feature` checklists, summary line and `--json` in scripts/premerge_check.py
- [X] T007 [US1] Add `-Check` and run the check in `-Release` (feature id from `feat/mg-NNN-...`, refuse on non-zero) in scripts/agent_slot.ps1

## Phase 4: User Story 2 - Reopens carry reasons; start times recorded (P1)

**Goal**: `ledger.py lint` reports REOPEN-NO-REASON, ATTEMPT-NO-GATE, NO-START, frozen drift; bind writes the start record.
**Independent Test**: governance.r6_ledger_lint

- [X] T008 [US2] Write tests/r6/process/test_ledger_lint.py: planted before/after ledgers (reopen without note → REOPEN-NO-REASON exit 1; with a new note, including an owner-reopen note → exit 0; attempts +1 without new run_id → ATTEMPT-NO-GATE; with new run_id → none; Round 6 in_progress without start → NO-START; unreadable before file → exit 2); `speckit_feature.write_started` writes `started.json` once (second call keeps the first value); `ledger.py set` copies `started_utc` from `started.json` into a record whose value is null; `ledger.py lint --before <same ledger>` on the repository (frozen part on) exits 0
- [X] T009 [US2] Implement `lint` (`--before`, `--base`, `--from`, `--no-frozen`) importing premerge_check frozen logic, and the started_utc copy in `set`/`record` in scripts/ledger.py
- [X] T010 [US2] Implement `write_started(spec_dir, fid, existing=None)` and call it after binding in scripts/speckit_feature.py

## Phase 5: User Story 3 - Gated specs stay frozen; amendments in numbered files (P2)

**Goal**: `premerge_check.py frozen` refuses FROZEN-DRIFT and AMENDMENT-UNREFERENCED, accepts referenced amendments.
**Independent Test**: governance.r6_spec_frozen_at_gate

- [X] T011 [US3] Write tests/r6/process/test_spec_frozen.py: planted gated spec edit → FROZEN-DRIFT exit 1; amendments/001.md named in notes → exit 0; same file not named → AMENDMENT-UNREFERENCED; `amendments/1.md` (not three digits) → FROZEN-DRIFT; pass without source_revision in range → NO-REVISION; repository frozen check for MG-644+ exits 0
- [X] T012 [US3] Implement `frozen_findings` and the `frozen` command in scripts/premerge_check.py
- [X] T013 [US3] Write docs/lab/engineering/rounds/round6/process-rules.md (pre-merge check, lint, start record, per-area test lists, generated-file regeneration, merge order, spec freeze and amendments)

## Phase 6: User Story 4 - Per-area test lists, generated files, merge order (P2)

**Goal**: no conflicts from test registration and generated files; golden branches merge last.
**Independent Test**: governance.r6_test_lists_per_area, governance.r6_generated_files_regenerated, governance.r6_merge_order

- [X] T014 [P] [US4] Write tests/r6/process/test_merge_order.py: planted branches (two plain, one under tests/fixtures/, one `*.expected.*`, one `*golden*`) → golden ones after all others, input order kept per group, golden paths named; unknown branch → exit 2
- [X] T015 [P] [US4] Write tests/r6/process/test_generated_files.py: temp copy of the UX inventory → check exit 0; hand-edited Markdown → GENERATED-DRIFT exit 1; regenerated (render from JSON) → exit 0; `list` names all five kinds; repository check exits 0
- [X] T016 [P] [US4] Write tests/r6/process/test_test_lists_per_area.py: repository top-level file has no `add_test(`; every tests/*/CMakeLists.txt included and every include exists; planted copies (add_test put back, list not included) fail naming the file; with `--build-dir`/`--config`, every snapshot name is listed by `ctest -N --show-only=json-v1`
- [X] T017 [US4] Implement `order` in scripts/premerge_check.py
- [X] T018 [US4] Implement scripts/generated_files.py (`list`, `check [--root] [--all]`)
- [X] T019 [US4] After a final `git merge main`: record tests/r6/process/test-names-before-split.txt from `ctest --preset windows-msvc-release -N`, split tests/CMakeLists.txt into tests/<area>/CMakeLists.txt files included with include() in the same order, re-configure, compare the name sets (identical), commit as one commit

## Phase 7: Polish & Cross-Cutting

- [X] T020 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_premerge_freshness|governance\.r6_ledger_lint|governance\.r6_test_lists_per_area|governance\.r6_generated_files_regenerated|governance\.r6_merge_order|governance\.r6_spec_frozen_at_gate)"` gives Total Tests: 6
- [X] T021 Run the six named tests in windows-msvc-release (below-normal, -j 8)
- [X] T022 Release build and full Release ctest after the final merge; core-release build and tests skipped (B6, the lead's gate covers them)
- [X] T023 Write .autonomy/evidence/MG-652/process-tooling.json (command, exit code, log sha256, revision for each run; replay timing; test-name comparison)
- [X] T024 Checklist count 0 (`grep -c "\- \[ \]" specs/652-*/checklists/*.md`) and the P9 final report

## Dependencies

- T001-T003 before all stories. US1 (T004-T007), US2 (T008-T010), US3 (T011-T013) and US4 (T014-T018) are independent after T003; US2's frozen part reuses T012. T019 is last before Phase 7 (it edits the file every branch edits). Phase 7 after all.

## Parallel examples

- T014, T015, T016 (separate test files). T013 (docs) beside any implementation task.

## Implementation strategy

- MVP: US1 (pre-merge check). Then US2, US3, US4; the CMake split as one late commit right after the final merge of main.
