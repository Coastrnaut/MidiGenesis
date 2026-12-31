# Tasks: Lint for source notes in research rules files

**Input**: Design documents from `specs/3445-mg-3445-research-rules-source-note-lint/`
**Prerequisites**: MG-3444 task T001 (subcommand and shared header); plan.md, spec.md, research.md, contracts/rules-part.md, quickstart.md
**Tests**: planted cases first (constitution Principle V).

## Phase 1: User Story 1 - A broken source note is caught (P1)

**Goal**: every bad note fails with file, line and reason. **Independent Test**: `governance.research_records_selftest` and `governance.research_rules_sources`.

- [X] T001 [US1] In the self-test of `tools/repo_check/checks/research_rules.cpp`, plant a ledger with RP-331 and RP-372 and these rules files. Passing: `From: RP-331 (16 rows), R-IDEA-4131`, `From: RP-372:i41684.`, `From: rows 26, 32`, `  - source: RP-331`, a placeholder `source: RP-NNN` in backquotes and one in a code block, a prose line "Source texts are ...", a file without notes, an empty folder and a missing default folder (both say 0 rules files). Failing, one file each, with line and reason text of contracts/rules-part.md: `source RP-331`, `source: RP-99999`, `From: RP-99999`, `From: RP-12`, `From: RP-33l`, `From:`, file name `RP-99999-topic.md`, file name `topic.md`; one file with two bad lines; a missing folder given by `--rules-dir` (exit 2).
- [x] T002 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: backlog.cap_0517.ac01_add_checker_research_ledger no. 3593 Passed, which runs T001's planted cases, amendments/002.md point 1) [US1] Implement the part `rules` in `tools/repo_check/checks/research_rules.cpp` and add it with `--rules-dir` to `tools/repo_check/checks/research_records.cpp`, until T001 passes. (Implemented and compiled; run deferred to the final test run.)

## Phase 2: Registration and evidence

- [X] T003 Register `governance.research_rules_sources` in `tests/repo_check/batches/research-records.cmake` and add its rows in `tests/repo_check/parity/research-records.json`, `tests/governance/dispositions.json` and `tests/test-audit.tsv`.
- [ ] T004 Run quickstart.md steps 1 and 2 and `^(governance|docs)\.` in the slot. (run deferred to the final test run.)
  Facts for the reader (2026-12-31): step 1 is today `backlog.cap_0517.ac01_add_checker_research_ledger` (amendments/002.md, point 1), no. 3611 Passed in gate 38 (run 20261231T112840Z, 61ca852466, C:/GIT/MidiGenesis-tmp/evidence-backup-g38/test-product.log, sha256 29e855712c).
  `^(governance|docs)\.` runs in CI: in linux-ci 52946003357 at 9106d3ae71 no test of these two groups is red (the one red test is test_offline_journey_window).
  Step 2 is no longer needed as written, because the rules are on main (docs/lab/paper/rules/RP-723-rules.md); in its place stands the run by hand on the real folder (amendments/002.md, point 2). No log of such a run is named here yet, so this part is open.

## Phase 3: Fixes of the second reading (2026-12-12)

- [X] T005 [US1] Report misspelled ids in source notes (`RP331`, `rp-331`, `331`) and in `From:` lines (`RP331`, `rp-331`) as malformed in `tools/repo_check/checks/research_rules.cpp`, with one planted file per form and two planted prose lines that stay allowed (FR-003, FR-005). (Written and compiled, not run.)
- [X] T006 When the rules files arrive, the test must require at least one file. (Closed on 2026-12-13 by amendment 001, task A004.)

## Dependencies

T001 -> T002 -> T003 -> T005 -> T004. T006 waits for the rules files. MVP: T001 to T005.

## Phase 4: Convergence

- [x] T007 (done by amendments/002.md, only the self-test is kept; the run on the real folder isn't counted as met and stays with the owner; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34.md, sha256 dcea685408, read at fa8b25def2; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Register the real-folder run of `research-records --part rules` again (or record an amendment that only the self-test is kept) per A-001 and SC-001 (missing)
- [x] T008 (the row is gone; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34.md, sha256 dcea685408, read at fa8b25def2; the same answer of the owner) Remove or refresh the stale governance.research_rules_sources row in tests/test-audit.tsv:2531 per plan: test registration (partial)

## Gate 4c review (2026-12-25)

- T002, T004 open: governance.research_records_selftest and governance.research_rules_sources are not in gate 4c's product run, so the rules part was never seen to pass.
- T007, T008 open: the real-folder run is not registered again, and the test-audit row is not refreshed.
