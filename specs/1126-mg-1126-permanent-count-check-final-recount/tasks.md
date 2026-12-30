# Tasks: MG-1126 Permanent count check and final recount (F43-G)

**Input**: specs/1126-mg-1126-permanent-count-check-final-recount/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: X06; the final recount waits for MG-1100, MG-1112..MG-1125.

## Phase 1: Setup

- [X] T001 Write tools/repo_check/data/docs-count-max.txt with the latest count record's total (one positive integer, "must not exceed the previous record's total")

## Phase 2: Foundational (tests first)

- [X] T002 Register `governance.r8_docs_count_live_planted` and `governance.r8_docs_count_live` in tests/repo_check/batches/mg-1126-count.cmake (one test and planted self-test cases, amendment 001)
- [X] T003 Write tests/repo_check/docs_count_live.cmake: build the tracked file list from git, drop `specs/` and every path containing `holdout` (case-insensitive), pass `--files`, `--rules tools/repo_check/data/docs-count-rules.tsv`, `--max-file`, `--ratchet-record`; run the full list as a non-gating second pass and print the spec-inclusive union (the shared driver and `--live`, amendment 001)
- [X] T004 Write the 6 planted cases in the same driver (planted roots under the test work folder): 39 pass; 40th at the root fails; 40th under `docs/` fails; guide moved into `tests/fixtures/` without a reader fails; guide renamed `.json` with a heading fails as UNKNOWN; a whole-top-level-folder rule is an input error (exit 2) (in the self-test, amendment 001)

## Phase 3: User Story 1 - Live tree counted on every gate (P1)

- [X] T005 [US1] Add `--max-file FILE` and `--ratchet-record TSV` (first planned as `--ratchet-prev N`, amendment 001) to tools/repo_check/checks/docs_count.cpp (fail when the file's value is above the number of rows of that record, or above 2,898); keep "starts no process, opens no connection"
- [ ] T006 [US1] Run `governance.r8_docs_count_live_planted` -> 6 of 6; `governance.r8_docs_count_live` -> pass at the ratchet value with 0 UNKNOWN (run deferred to the final test run) 2026-12-30: of the two runs, the planted cases passed (governance.r8_docs_count_selftest, windows-ci run 52648030020 on a14ae37733). The live test isn't in that run: it stays retired since cf1b87619f. **Ended, not done** (amendments/002.md, ruling 558; read by the reader of C:/GIT/MidiGenesis-tmp/closeout/reads-g22-d.md part 6).

## Phase 4: User Story 2 - Rules explicit and matching the record (P1)

- [X] T007 [US2] Write tools/repo_check/data/docs-count-rules.tsv (`<pattern>\t<tool-config|data>\t<reason>`, non-empty reason, no whole top-level folder, prose-like data entries only with a reader in MG-1006's reads.tsv) porting counting rule v1's R01, R02 and R13 classes narrowed per FR-002 (readers by text search, amendment 001)
- [X] T008 [US2] Add `--record TSV` to tools/repo_check/checks/docs_count.cpp printing `ONLY-LIVE <path>` / `ONLY-RECORD <path>`; exit 1 on any line
- [X] T009 [US2] Write count record 2 (rule version 2) on the landing commit with the rule-by-rule difference from v1 and every path whose class changed; set the ratchet to its total; record 1 untouched
- [X] T010 [US2] Document the ratchet rise rule (FR-009: new count record naming each added path, reason, owner approval verbatim and time) in the record's header and use it for the paper merge's temporary rise if it occurs (in amendment 001)

## Phase 5: User Story 3 - Final recount (P2)

- [ ] T011 [US3] After the last F43 wave: write the final count record (path, owner, class, total, headroom), set tools/repo_check/data/docs-count-max.txt to 39, run `governance.r8_docs_count_live` (pass, 0 UNKNOWN) and `--record` against the final record (0 lines) (open: after the last cleanup wave)

## Phase 6: Polish

- [ ] T012 Confirm the live test runs in the gate and in the Windows, Linux and macOS CI jobs (Release suite); targeted tests: the two new tests, `governance.r8_docs_count_selftest`, `governance.r8_docs_spec_absence_fixture`, `^(governance|docs)\.` (registered for every platform; run deferred to the final test run) 2026-12-30: the live test is retired, so the task can't be met as written; r8_docs_count_selftest and r8_docs_spec_absence_fixture passed in the same CI run. **Ended, not done** (amendments/002.md, ruling 558; read by the reader of C:/GIT/MidiGenesis-tmp/closeout/reads-g22-d.md part 6).

## Dependencies

T001 -> T002 -> T003, T004 -> US1 (T005-T006) -> US2 (T007-T010; T007 and T008 in parallel) -> waves of MG-1123..MG-1125 lower the ratchet -> US3 (T011) -> T012.

## Parallel example

T007 (rules file) and T008 (record mode in docs_count.cpp) touch different files.

## Implementation strategy

MVP: the planted cases and the live test at the ratchet (US1); then rule v2 and record agreement (US2); the final recount (US3) closes F43.
