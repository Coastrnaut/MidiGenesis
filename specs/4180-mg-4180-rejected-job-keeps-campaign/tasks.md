# Tasks: One rejected job does not end a whole campaign (MG-4180)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/campaign-command.md
**Tests**: required (brief: a test on the user's way per AC, each with its planted fault).
**CTest regex**: `^cli\.mg4180\.` (touched area: `^core\.r6_campaign_guards$|^cli\.campaign_|^cli\.r6_campaign_guard_flag$|^unit\..*[Cc]ampaign|^core\.r7_campaign_identity`).

## Phase 1: Setup

- [X] T001 Add tests/fixtures/campaign_rejected_job.json: evolution population 6, generations 3, survivors 3, elites 1, diversityWeight 0.3, mutationRate 0, crossoverRate 0, stagnationLimit 3; jobs `synthwave-a` (synthwave, seed 3, form intro:4,verse:4,outro:4, evolutionSeed 11), `experimental-0` (experimental, same seed/form/evolutionSeed, `"theme": {"recurrenceCeiling": 0}`), `synthwave-b` (as synthwave-a, evolutionSeed 12)

## Phase 2: Foundational

- [X] T002 In include/midigenesis/evolution/campaign.h add `JobResult::status` ("done" | "rejected", default "done") and `JobResult::codes`, `CampaignReport::jobsRejected` and `CampaignReport::rejected`; in src/evolution/campaign.cpp write `status`/`codes` in jobResultToJson only when rejected, read them back, and let loadCheckpoint accept an empty bestMidiSha256 only for status "rejected"

## Phase 3: User Story 1 - the later jobs run (P1)

**Independent test**: `cli.mg4180.run`. Planted fault: the present `return R::fail("campaign.job_failed", ...)` at the guard rejection -> exit 6 with job_failed and no best.mid for synthwave-b.

- [X] T003 [US1] In execute (src/evolution/campaign.cpp) on a guard rejection write jobs/<id>/result.json (schema midigenesis.campaign-job, status rejected, codes, flagged, guard block, request, evolutionSeed, weightProfile; no best.mid), push the entry to cp.completed, count the job in session.jobsRun, persist, call onJobDone, and go on
- [X] T004 [US1] Report: jobsCompleted counts done jobs, jobsRejected and rejected (id, codes, in job order) set from the checkpoint, bestJob among done jobs; reportToJson writes `jobsRejected` and `rejected` only when > 0
- [X] T005 [US1] cmdCampaign (src/cli/main.cpp): summary gains ` rejected=N` before ` guard=` when N > 0; one stderr line `campaign: job '<id>' rejected: <codes>` per rejected job; exit 6 when N > 0; the progress callback prints `job <id> rejected k/N flagged=<n> codes=<codes>` for a rejected job
- [X] T006 [US1] tests/cli/mg4180_rejected_job.cmake mode `run`: the fixture -> exit 6; output names experimental-0 rejected with at least one code; best.mid of synthwave-a and synthwave-b; experimental-0/result.json status rejected and no best.mid; campaign_report.json jobsRejected 1, jobsCompleted 2
- [X] T007 [US1] Update tests/core_standalone/r6_campaign_guards_check.cpp: the zero-ceiling plain job now returns ok with jobsRejected 1, rejected[0].codes not empty, no best.mid (SC-004, the one changed expectation; header comment says so)

## Phase 4: User Story 2 - faults still stop (P1)

**Independent test**: mode `fault`. Planted fault: treat the write error as a rejection -> exit 6 and synthwave-b runs.

- [X] T008 [US2] Mode `fault` of tests/cli/mg4180_rejected_job.cmake: a folder where jobs/synthwave-a is a file -> exit 3, no jobs/synthwave-b folder

## Phase 5: User Story 3 - a resume repeats nothing (P2)

**Independent test**: mode `resume`. Planted fault: leave rejected entries out of the checkpoint -> the resume runs experimental-0 again (`ran=1`).

- [X] T009 [US3] Mode `resume`: after a full run, `campaign --resume` -> `ran=0`, exit 6, the rejected line again; a fresh folder with `--max-jobs 2` -> exit 6 with `ran=2`, then `--resume` -> `ran=1` and synthwave-b has best.mid

## Phase 6: Polish

- [X] T010 Register `cli.mg4180.{run,fault,resume}` in tests/cli/CMakeLists.txt beside cli.r6_campaign_guard_flag (TIMEOUT 600; each mode uses its own folder)
- [ ] T011 Build from the combined drop (no own build); run the regexes; plant the three faults once each and record them caught

## Dependencies

T001, T002 first; US1 (T003-T007) needs T002; US2 and US3 need T003. T010 after T006, T008, T009.
Parallel: T001 and T002 (different files); T006 and T007 (different test files).

## Implementation strategy

MVP = US1. Then the fault and resume modes, registration, the run from the combined drop.

## Phase 7: Convergence

- [ ] T012 Run `^cli\.mg4180\.` and the touched-area regex from the combined drop, plant the three faults of converge.md once each and record them caught; the no-candidate stop and the all-rejected case stay judged by reading, per FR-003 and SC-001..SC-004 (partial: written, not yet built or run)

## Gate 4c review (2026-12-25)

- T011 and T012 open: cli.mg4180.* passed in gate 4c, but no run of the three planted faults is recorded (only the patches exist in spec-handover/).
