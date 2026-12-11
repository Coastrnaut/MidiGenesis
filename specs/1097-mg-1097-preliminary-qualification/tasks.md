# Tasks: Preliminary qualification (phase 6A)

**Input**: `specs/1097-mg-1097-preliminary-qualification/` (plan, spec, research, data-model, contracts/qualification.md, quickstart)
**Tests**: requested (FR-012 planted sets with a hand-written expected table); written before the driver.
**Start rule**: implement waits for MG-1051, MG-1091 and MG-1096 (schedule rule 2); owner tasks and host runs only in
WIN (after Sat Dec 12 23:59 EST). The S1 test folder is appended in merge order.

## Phase 1: Setup

- [ ] T001 Confirm cmake/release_candidate.cmake, tools/release/checklist.json (15 areas) and the MG-1096 record schema `mg.first_song_record/1` are on the base; note SHAs in specs/1097-mg-1097-preliminary-qualification/plan.md divergence note (no FR/SC change)

## Phase 2: Foundational (templates and expected table)

- [ ] T002 [P] Create tools/release/templates/owner_task.json: schema "mg.owner_task/1", `task_id` one of AC01..AC05, `outcome` completed | partial | declined, fields time_min, help, kept_material, frustration, next_change, candidate (40-hex)
- [ ] T003 [P] Create tools/release/templates/host_report.json: schema "mg.host_report/1", host REAPER | Ableton Live, os (Ableton must be Windows), smf_export_version (must be 3), steps import/edit/export/reimport each ok | failed | skipped, candidate
- [ ] T004 [P] Create tools/release/templates/starter_review.json: schema "mg.starter_review/1", entries[] {path, sha256, mg_version, seed, import_steps, verdict approved | rejected, note}, candidate
- [ ] T005 Write the hand-written expected table tests/governance/r8/qualification/expected_status.tsv (set, area, expected_status, expected_reason_fragment) for the nine planted sets of FR-012; the reviewer is not the driver's author

## Phase 3: User Story 1 - Technical rows bound to one candidate (P1) MVP

**Independent test**: planted sets stale_sha, dirty_tree, rerun_only, midi_failure give the expected statuses.

- [ ] T006 [US1] Add planted sets stale_sha, dirty_tree, rerun_only, midi_failure under tests/governance/r8/qualification/ (run logs plus an MG-1096 record)
- [ ] T007 [US1] Write tests/governance/r8/qualification.cmake: build a planted git repository like tests/governance/repo_structure/release_candidate.cmake, run each set through cmake/qualification.cmake and compare `area` lines with expected_status.tsv; print `qualification_fixture: OK`
- [ ] T008 [US1] Implement `-DMODE=bind-technical` in cmake/qualification.cmake: refuse unknown area or a log with no result line; offline_first_song reads `journey.status` from the MG-1096 record (`passed` -> technical_pass); call release_candidate.cmake -DMODE=bind with KIND product_run and the log/record as FILES (FR-002, FR-003, FR-004)
- [ ] T009 [US1] Register `governance.r8_qualification` in tests/governance/CMakeLists.txt beside the other tests/governance/r8/*.cmake tests (S1 order; `-DREPO_CHECK=$<TARGET_FILE:mg_repo_check> -DSOURCE=${PROJECT_SOURCE_DIR}`; SKIPPED without git; TIMEOUT 300)

## Phase 4: User Story 2 - Owner pop tasks and host records (P2)

**Independent test**: sets wrong_recorder, missing_task, unavailable_host, reaper_v2 give the expected statuses.

- [ ] T010 [US2] Add planted sets wrong_recorder, missing_task, unavailable_host, reaper_v2 under tests/governance/r8/qualification/
- [ ] T011 [US2] Implement `-DMODE=bind-owner` for owner_task: validate schema and candidate == HEAD; bind `human_task` with recorder owner under musician_tasks, plus offline_first_song for AC01 and inspector_presets for AC04/AC05; `declined` -> not_run "owner declined" (FR-005, FR-006)
- [ ] T012 [US2] Implement bind-owner for host_report: smf_export_version != 3 is refused; Ableton only with os Windows; any failed step -> blocker; bind `host_report` under midi_daw (FR-007)
- [ ] T013 [US2] Document the automated REAPER v3 run as a bind-technical call for midi_daw in quickstart.md step 2 (engineering recorder)

## Phase 5: User Story 3 - Starter MIDI rights review (P2)

**Independent test**: sets starter_missing and starter_digest give blocker and stale.

- [ ] T014 [US3] Add planted sets starter_missing, starter_digest with a planted sample list under tests/governance/r8/qualification/
- [ ] T015 [US3] Implement bind-owner for starter_review with required `-DSAMPLES=<installed sample list>`: entries must equal the list by path; digest mismatch -> stale; missing or rejected entry -> blocker naming the file; a duplicate entry for one path is refused (SC-004); bind `rights_review` under starter_midi (FR-008, FR-008a, FR-009)

## Phase 6: User Story 4 - Honest scope summary (P3)

**Independent test**: a mixed set gives a summary whose sections match the evaluation lines exactly.

- [ ] T016 [US4] Implement `-DMODE=summary`: run release_candidate.cmake -DMODE=evaluate, sort `area <id> <status>` lines into qualified / technical only / missing human or host / unsupported scope / blocker, write `<EVIDENCE>/summary.txt` with the candidate SHA; stale records are listed under "missing human or host" or "technical only" with "re-run on <sha>" (FR-011); exit 1 when any evaluation area line is missing (FR-010, FR-011)
- [ ] T017 [US4] Add a mixed planted set and its expected summary sections to expected_status.tsv; assert no area appears under "qualified" unless all its kinds pass (SC-005)

## Phase 7: Polish

- [ ] T018 Run `governance.r8_qualification` plus `^(governance|docs)\.` through the test token (cycle-time rule 2)
- [ ] T019 Confirm no change to tools/release/checklist.json, cmake/release_candidate.cmake or tools/repo_check (FR-001) and that no planted test reads under docs/ (FR-008a)
- [ ] T020 On the WIN candidate: bind the six technical rows, hand the owner the three templates, bind returned files into .autonomy/evidence/MG-1097/<sha>/, run summary; decision stays HOLD (FR-013)

## Dependencies

Phase 2 before all stories; US1 before US4 (summary needs bound rows); US2 and US3 independent after Phase 2.

## Parallel examples

T002-T004 together; T010 and T014 together.

## Implementation strategy

MVP: US1 with the planted harness. Then US2/US3 data paths, then the summary. Commit after each task.
