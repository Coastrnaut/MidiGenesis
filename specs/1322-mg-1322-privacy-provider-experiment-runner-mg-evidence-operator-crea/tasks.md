# Tasks: Resume a planned campaign without replaying finished cells (MG-1322)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/campaign.md

**Test regex (targeted run)**: `^(backlog\.cap_0036\.ac0[1-3]_.*|evidence\.r8_kit_ops_(cancel|modes)|evidence\.r8_kit_rec_.*|governance\.(interface_index|r6_test_honesty))$`

Operator only (never an agent, never in a test): paid or local-model campaigns. Every task below uses mock transport and
planted run folders only.

## Phase 1: Setup

- [x] T001 Write RESUME.md (stage, open tasks) in specs/1322-mg-1322-privacy-provider-experiment-runner-mg-evidence-operator-crea/RESUME.md
- [x] T002 [P] Definition fixture tests/evidence/campaign/mock-campaign.json (copy of tests/evidence/kit/runs/mock-dev.json with one arm `reply` = `mock_reply/1`, `requested_mode` "mock", seeds [1, 2], requested budget 0) for the 3-brief set tests/evidence/kit/briefs/three.json (6 cells)

## Phase 2: Foundational

- [x] T003 In tools/evidence/kit/run/run.cpp add flag option `rerun-interrupted` to `kit run` (usage string updated); without `--resume`: exit 2 `evidence.usage.argument`; mode paid or local_model: exit 7 `evidence.kit.rerun_not_allowed` before plan.json, artifacts/ or work/ is written (check placed before `fs::create_directories`)

## Phase 3: User Story 1 - resume without replay (P1)

**Independent test**: `backlog.cap_0036.ac01_resume_without_replay`

- [x] T004 [US1] In tools/evidence/kit/run/run.cpp, after the interrupted lines are appended (run.cpp:206-219) and only with the option in modes offline_development, mock, replay: collect eligible cells per data-model.md ("a `failed` line with code `evidence.kit.interrupted`; no line with `attempt` 2; no non-`.part` file `artifacts/<id>-*`"), remember each interrupted line's 1-based journal line number, and in the main loop run each eligible cell once more with `started` and terminal lines carrying `"attempt": 2` and `"rerun_of": <line number>`; artifact name `<id>-a2-<artifact name>`; the `last` map takes the rerun's status; non-eligible cells unchanged
- [x] T005 [US1] tests/evidence/campaign/campaign.cmake (first line `cmake_minimum_required(VERSION 3.25)`) MODE resume: `kit plan` T002 over three.json; `kit run` with `--test-pause-file`, `--test-pause-at 4`, TIMEOUT 20 (killed at cell 2's artifact write, pause file shows `PAUSED 4 artifact:<cell 2 id>`); `kit run --resume --rerun-interrupted`: exit 0; cell 1 has exactly 1 `started` line; cell 2 has 2 attempts (interrupted failed, then attempt 2 ok with `rerun_of`); 6 artifacts, 6 index rows; sum of `spy.mock_calls` on finish lines equals that of an uninterrupted run of the same plan in a second folder (SC-002); spy real_sends 0
- [x] T006 [US1] Same script: resume without the option gives cell 2 `failed` interrupted only and 5 artifacts (old route); MODE resume also pauses at point 5 (`index:` of cell 2, artifact already renamed) in a third folder: with the option cell 2 is not rerun and `kit campaign-check` fails with `evidence.kit.campaign.orphan_output`; a cell interrupted twice (pause again at the rerun's artifact write, then resume with the option) is not run a third time and the check fails C1 for it; a paid-mode plan with `--resume --rerun-interrupted` exits 7 `evidence.kit.rerun_not_allowed` and the run folder stays absent; `--rerun-interrupted` alone exits 2

## Phase 4: User Story 2 - caps (P1)

**Independent test**: `backlog.cap_0036.ac02_campaign_caps`

- [x] T007 [US2] Create tools/evidence/kit/run/campaign.cpp with `Command campaignCheckCommand()` ("kit campaign-check", schema `mg.kit.campaign_check/1`, valueOptions run-dir, out; flag json); declare it in tools/evidence/kit/run/run.h; add to `runCommands()` in tools/evidence/kit/run/report.cpp:167; add kit/run/campaign.cpp to mg_evidence_lib in tools/evidence/CMakeLists.txt
- [x] T008 [US2] In tools/evidence/kit/run/campaign.cpp read plan.json (exit 3 `evidence.kit.campaign.malformed` when absent, its plan_sha256 does not match `planSha256`, or an operation is unknown to `findOperation`), attempts.jsonl (torn last line ignored as in kit run), index.csv and the artifacts listing; rules C1..C8 of data-model.md with the codes there (C4 "more than 2 attempts, or an attempt 2 without an interrupted attempt 1"; C5 `spy.mock_calls` > `maxCalls`; C6 bytes > `maxOutputBytes`; C7 requested budget != 0 in a no-send mode; dry_run: one `not_sent` line per cell is its result); report per data-model.md, `--out` via `atomicWrite`, exit 0 pass / 7 fail / 3 malformed / 2 usage; reads only; no program, no network
- [x] T009 [US2] campaign.cmake MODE caps: the resumed folder of T005 passes (exit 0, planned 6, with_one_result 6); planted copies each break one cap and fail with their code naming the cell: a third `started` line (C4), `spy.mock_calls` 2 on a `mock_reply` line (C5), an artifact padded past 4096 bytes with its index row updated (C6), the zero-budget cap: the definition validator already refuses a non-zero budget in a no-send mode (`mode_budget`) and a hand-edited budget in plan.json breaks plan_sha256, so the planted budget-edited plan.json must give exit 3 `evidence.kit.campaign.malformed` (C7 stays as a defence for a plan whose sha matches; it is reported in the budget field of every report); a dry-run campaign passes with one `not_sent` per cell; an environment-mismatch run (all not_run) fails C1

## Phase 5: User Story 3 - planted full restart (P1)

**Independent test**: `backlog.cap_0036.ac03_planted_full_restart`

- [x] T010 [US3] campaign.cmake MODE restart: copy the T005 folder and append, for every ok cell, a `started` line, a second `ok` line, a second artifact `<id>-r-<name>` and its index row; `kit campaign-check` exits 7 with `evidence.kit.campaign.replayed` naming all 6 cells (cell 1 included) and `extra_output`; a copy with only one extra artifact for one cell fails `extra_output` for that cell only; the check leaves every file byte-identical

## Phase 6: Polish

- [x] T011 Register `backlog.cap_0036.ac01_resume_without_replay`, `backlog.cap_0036.ac02_campaign_caps`, `backlog.cap_0036.ac03_planted_full_restart` in tests/evidence/CMakeLists.txt (`-DEXE=$<TARGET_FILE:mg_evidence> -DSRC=${CMAKE_CURRENT_LIST_DIR}/campaign -DKIT=${CMAKE_CURRENT_LIST_DIR}/kit -DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0036_<mode> -DMODE=<resume|caps|restart>`, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "campaign: OK"); rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted); one reviewed entry in tests/r6/end_user_paths/honesty-reasons.json
- [x] T012 Document `--rerun-interrupted` and `kit campaign-check` in the MG-1043 contract reader docs (tools/evidence/kit/run/run.h header comment and the `c.summary` lines); run `interface_index.cmake -DMODE=check` (regenerate tests/resources/generated/reference/interfaces/interface-index.json only if it reports the new schema or command) and `mg_repo_check cmake-script-policy`
- [x] T013 Build `mg_evidence`, run the test regex above (the old `evidence.r8_kit_ops_cancel` must pass unchanged), fill plan Results in specs/1322-mg-1322-privacy-provider-experiment-runner-mg-evidence-operator-crea/plan.md, delete RESUME.md

## Dependencies

T001, T002 -> T003 -> T004 -> T005, T006 (US1). T007 -> T008 -> T009 (US2; T006's orphan case needs T008). T010 needs
T005's folder and T008. T011..T013 last. T002 [P] beside T003.

## Strategy

MVP is US1 (resume without replay). US2 adds the check and caps, US3 the planted restart. No splits.

Run note (23 December 2026): T001 RESUME.md was never written, because the work ran in one sitting. T013 deleted nothing. The definition (T002) has two mock_reply arms and one seed, because kit plan needs 2 to 16 arms. It is still 6 cells.

## Phase 7: Convergence

The code and tests of T014 to T017 (commit e9673d8547) were first built and run on 23 December 2026 (74 of 76 tests pass at 5c415df0ad; the other two need programs outside this build, see plan.md Results). A box is
ticked only after the build and the named test have passed. Two tests are new, so configure first; target `mg_evidence`.

- [x] T014 Do not start a rerun cell whose preparation failed; record it as attempt 2 with `rerun_of` (tools/evidence/kit/run/run.cpp, preparation loop); `evidence.campaign_rerun_prepare` per FR-010 (missing)
- [x] T015 Two seeds and two different arms in tests/evidence/campaign/mock-campaign.json (12 cells), every resumed output compared with an uninterrupted run; `evidence.campaign_seeds`, `backlog.cap_0036.ac01_resume_without_replay`, `backlog.cap_0036.ac03_planted_full_restart` per US1/AC1, SC-001 (partial)
- [x] T016 Test rule C7 on a plan with a budget and a right plan_sha256 (tests/evidence/campaign/campaign.cmake MODE caps); `backlog.cap_0036.ac02_campaign_caps` per SC-003 (missing)
- [x] T017 Call a cell replayed when it is started after any finish line but the interrupted record (tools/evidence/kit/run/campaign.cpp); `backlog.cap_0036.ac02_campaign_caps` per FR-001 (partial)
- [x] T018 Show that each planted fault of C:/GIT/MidiGenesis-tmp/spec-handover/planted-1322-*.patch turns its test red, on a scratch copy only per SC-003 (missing)

Logs of T001 to T018 (one line per file in C:/GIT/MidiGenesis-tmp/spec6-logs/g011/INDEX.txt): T005, T006, T009, T010 and T013
first-version-1322-test.log; T014 to T017 test-70f1795ae4.log and test-5c415df0ad.log; T018 plants/plant-1322-<name>.test.log.
The other tasks are texts and code without a run of their own. The 6 cells and the one arm in T002, T005 and T009 are the
first plan; since T015 the campaign has 12 cells (two arms, three briefs, two seeds).

## Phase 8: Convergence

- [ ] T019 Bring evidence.campaign_rerun_prepare into the gate (drop the `full` label or fold the case into backlog.cap_0036) per FR-010 (partial)
- [ ] T020 Bring the byte-identity check of evidence.campaign_seeds into the gate per SC-001 and FR-002 (partial)
- [ ] T021 Check the "campaign pass:" summary text of kit campaign-check in a gate test per FR-005 (partial)
