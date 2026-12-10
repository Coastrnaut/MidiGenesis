# Tasks: MG-1125 Retire and merge waves (F43-F)

**Input**: specs/1125-mg-1125-retire-merge-waves/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: X06; merges also need their MG-1100 targets (FR-001).

## Phase 1: Setup

- [ ] T001 Create tests/fixtures/r8_waves/ with an empty approvals.tsv (header `approval id<TAB>path<TAB>words verbatim<TAB>time EST<TAB>session<TAB>research confirmation|-`) and add `tests/fixtures/r8_waves/** -text` to .gitattributes

## Phase 2: Foundational (tests first)

- [ ] T002 Register `governance.r8_wave_rows` (self-test, then the check over every wave file) in tests/repo_check/batches/mg-1125-waves.cmake
- [ ] T003 Implement `mg_repo_check wave-rows` in tools/repo_check/checks/wave_rows.cpp: wave header `# wave <NN> <retire|merge> <rule> <owner>`, rows `path<TAB>disposition<TAB>rule<TAB>last commit (40 hex)<TAB>target file|-<TAB>target heading|-<TAB>approval id`, "at most 50 rows; one rule and one owner; no path containing `holdout`"; each path a retire/merge row of the latest count record, absent at the head, approved (research rows R23 steering history and R27 need a non-empty confirmation), and for merges the target file present with the heading; `--record` mode (every counted path at the head has a row); `--self-test` plants not-a-row, no approval, missing target heading, research row without confirmation
- [ ] T004 Run `governance.r8_wave_rows` with no waves -> pass; self-test catches 4 of 4

## Phase 3: User Story 1 - Retire waves (P1)

- [ ] T005 [US1] Build R19 retire waves (274 rows, by area, at most 50 each) in tests/fixtures/r8_waves/wave-NN.tsv from the latest record's disposition list, name lists filtered with `grep -iv holdout`; drop rows with live readers or protected status
- [ ] T006 [US1] Per wave: record approvals in tests/fixtures/r8_waves/approvals.tsv; migrate readers until `governance.r8_fold_readers` passes; `git rm` the files; run `governance.r8_wave_rows`; land through a batch gate; write a new count record (`mg_repo_check docs-count --record`); on failure revert the wave commit
- [ ] T007 [US1] Repeat T005-T006 for R21 (1) and R22 engineering records (10)

## Phase 4: User Story 2 - Merge waves (P1)

- [ ] T008 [US2] Build merge waves by target volume (MG-1100 reference 11, composer guide 18, engineering guide 4, research guide 1); for each row name the target file and heading
- [ ] T009 [US2] Per merge wave: write the content into the target heading (research-guide content through the research session), then the T006 steps
- [ ] T010 [US2] Merge the 5 agent runbooks (`docs/lab/agents/{README, build-engineer, engineering-lead, project-manager, research-lead}.md`) into CLAUDE.md engineering sections in the daily amendment window, CLAUDE.md-only commits, quoting the owner approval for operative-rule changes (research-lead content through the research session); then retire the runbook files per T006

## Phase 5: User Story 3 - Records, research history and steering (P2)

- [ ] T011 [US3] With research's confirmation, retire R23 steering history (4) and R27 research history (60) per T006
- [ ] T012 [US3] Write rows for the 17 cited-untracked paths that are tracked at the record's commit and for every document added after 597bcf918 (untracked ones listed "not tracked"); run `mg_repo_check wave-rows --record` -> pass
- [ ] T013 [US3] Merge `steer.md`'s operative rules into CLAUDE.md (amendment window, owner approval quoted); after the citing items are recorded retire `docs/lab/engineering/steer.md` and `docs/lab/round8/inventory-review.md` per T006; `rounds/post-experiments-sweep.md` only after the sweep closes

## Phase 6: Polish

- [ ] T014 Targeted tests: `governance.r8_wave_rows`, `governance.r8_fold_readers`, `^(governance|docs)\.`, tests/repo_check suite; report per rule the landed, stayed and remaining rows and the latest total

## Dependencies

T001 -> T002 -> T003 -> T004 -> US1 (T005-T007) and US2 (T008-T010, after MG-1100) in either order -> US3 (T011-T013; T013 last) -> T014.

## Parallel example

Retire waves (US1) and merge waves (US2) touch different files and can be prepared at the same time; each lands through its own gate.

## Implementation strategy

MVP: the wave-rows check (T003) and the first R19 wave. Then the remaining retire waves, the merges, and steering last.
