# Tasks: A factory call whose job object cannot be made is refused before anything is sent

**Input**: Design documents from `specs/4698-mg-4698-job-object-failure-refuses/` (plan.md, spec.md, research.md,
data-model.md, contracts/job-object-refusal.md, quickstart.md)

**Tests**: Requested (spec FR-007, SC-001..SC-005): tests first, then the code. The fake program only, never Claude Code.

**Build rule (lead, 2026-12-25)**: no build until the lead names a slot. Every task marked **(slot)** waits for it;
code and test text can be written before.

**Ticks**: a task is ticked only from its own evidence (a log named in the tick); the checklists stay for a second reader.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: cli.factory_job_object_refused no. 4441, cli.factory_job_object_ended_itself no. 4442 and cli.factory_job_object_unchanged no. 4443 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. "Text" is a text-only box (the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt). Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register the test program `factory_job_object` in tests/cli/CMakeLists.txt beside MG-4574's `factory_plan_argv` (mg_qt_tests, links Qt6::Core and mg_core, MG_WS_EXE and the fake's target as for factory_plan_argv, `add_dependencies(... midigenesis_ws)`), with tests `cli.factory_job_object_refused`, `cli.factory_job_object_ended_itself` and `cli.factory_job_object_unchanged`, each `PASS_REGULAR_EXPRESSION "factory_job_object: OK <mode>"`, TIMEOUT 600, registered only `if(WIN32)` (research R8)

## Phase 2: Foundational (seams, before any story)

- [x] T002 (gate 32; g34d) [P] In tests/tools/fake_claude_cli.cpp add (a) `FAKE_CLAUDE_MODE=exit_now:N` (0..255): after the `FAKE_CLAUDE_COUNT` line and before standard input is read, exit with N and write no record; (b) `FAKE_CLAUDE_REQUESTS`: a file that gets `start` at each start and `request <sha256>` each time standard input has been read to its end, before any reply; document both in the header comment and in a new amendment specs/1205-mg-1205-cli-fake-and-flags/amendments/002.md (the folder is gated: amendment 001 exists), not in its contract file (research R7; analysis C1, U1, I1)
- [x] T003 (gate 32; g34d) Add `int testJobFail = 0;` to `ClaudeCliConfig` in include/midigenesis/qt/claude_cli.h with the comment "MG-4698 test seam (the factory sets it only for its fake program): 0 none, 1 the job step reports failure while the program runs, 2 the runner first waits up to 5 s for the program to end by itself, then the job step reports failure" (data-model.md, seam table)
- [x] T004 (gate 32; g34d) Add `int testJobFailCell = 0; int testJobFailMode = 0;` to `FactoryCliRouteFacts` in include/midigenesis/qt/factory_cli_route.h, and in src/qt/factory_cli_route.cpp set `cfg.run.testJobFail = f_.testJobFailMode` only when `f_.program.fake` and the attempt folder's cell folder name equals the three-digit cell number `testJobFailCell` (research R6)
- [x] T005 (gate 32; g34d) In src/cli_ws/factory_host.cpp add `FAKE_CLAUDE_REQUESTS` (not `FAKE_CLAUDE_COUNT`: tests/cli/factory/test_factory_auto_usage.cpp:293 counts only usage starts in it) to the fake's passed-through variables (the list at :61-63; analysis C1), and inside the `--fake-claude` branch beside `--fake-extra-arg` read `--fake-job-fail N` (mode 1) and `--fake-job-fail-after-exit N` (mode 2), N a whole number from 1; anything else is `cli.usage` "--fake-job-fail is a song number" (contract, test seams)

## Phase 3: User Story 1 - refused, nothing sent, the run pauses (Priority: P1) MVP

**Goal**: A failed job step ends the program before the request, refuses with `cli.job_object` (not started), and the
factory pauses with the other songs untouched.

**Independent test**: `cli.factory_job_object_refused`.

### Tests for User Story 1 (write first; red before T008-T009)

- [x] T006 (gate 32; g34d) [US1] Write mode `refused` in tests/cli/factory/test_factory_job_object.cpp (modelled on tests/cli/factory/test_factory_plan_argv.cpp: `midigenesis_ws factory plan|consent|run` with `--fake-claude` only, a temporary run folder, the fake's `FAKE_CLAUDE_REQUESTS` (one `start` line per start and one `request <sha>` line per request received)): 10 cells, `--fake-job-fail 3`. Check: cells 1-2 replied; cell 3's attempt record has outcome `refused`, category `job_object`, action `pause`, reached model false, failure code `cli.job_object`, a message and next step containing "nothing was sent", the next step naming the rerun command; the requests file has exactly 2 `request` lines and 2 or 3 `start` lines (cell 3's program is ended right after its start, so its `start` line may not be written yet; it received nothing); cells 4-10 have no attempt folder; the run's state is paused. Then `factory run` again with the same seam option: cell 3 has no attempt-2 and its record is unchanged, cells 4-10 replied, 7 more `start` lines and `request` lines 2 + 7 = 9; then `factory rerun --cell 3` without the seam: exactly 1 more `start` and 1 more `request` line, cell 3's attempt-2 replied (SC-001, SC-003). Enter and Esc are not new here: they act on a paused run through the existing refused-cell rule (MG-4047) and its tests, which this feature does not change; T017 names those tests (analysis G1). Prints `factory_job_object: OK refused` only when every check holds.

### Implementation for User Story 1

- [x] T007 (gate 32; g34d) [US1] In src/qt/claude_cli.cpp job block (after `p.start()`, before the first `p.write`): compute `joined` as today; apply the seam (`testJobFail == 1`: treat as not joined and close the handle; `testJobFail == 2`: first `p.waitForFinished(5000)`, then treat as not joined); when not joined: if `p.state() == QProcess::NotRunning || p.waitForFinished(0)` (a look without waiting; the state alone may not be updated yet, analysis A1) go on to the normal read path (User Story 2); else `p.kill()`, `const bool gone = p.waitForFinished(5000)`, set `r.started = false`, and `return refused(std::move(r), FailureKind::Unsupported, "cli.job_object", "the program could not be put into a job that can end it, so it was ended before the request was written; nothing was sent" + (gone ? "" : " (the program could not be ended)"))`. The request is never written on this path (contract, research R1-R4)
- [x] T008 (gate 32; g34d) [US1] In src/ai/factory/factory_run.cpp, next to the `factory.argv_mismatch` line (:319), add `if (f.code == "cli.job_object") return {"job_object", "refused", "pause", "nothing was sent: this computer could not put Claude Code into a job that can end it; " + again};` with the comment "MG-4698: the program was ended before the request; the run pauses and the cells not sent wait" (research R5)
- [x] T009 (gate 32; g34d) [US1] **(slot)** Build `midigenesis_ws mg_qt_tests mg_core_tests` through the build token at -j 5 and run `ctest -R "^cli\.factory_job_object_refused$"` through the test token; record the log path here

## Phase 4: User Story 2 - a program that ended by itself keeps its result (Priority: P2)

**Goal**: A job step that fails because the program has already ended is not a refusal.

**Independent test**: `cli.factory_job_object_ended_itself`.

- [x] T010 (gate 32; g34d) [US2] Write mode `ended_itself` in tests/cli/factory/test_factory_job_object.cpp: 1 cell, `FAKE_CLAUDE_MODE=exit_now:7`, `--fake-job-fail-after-exit 1`. Check: cell 1's record has the fake's exit code 7 and the existing failure code for an exit without a reply, never `cli.job_object`; reached model as today for a started program (SC-002). Prints `factory_job_object: OK ended_itself`.
- [x] T011 (gate 32; g34d) [US2] **(slot)** Run `ctest -R "^cli\.factory_job_object_ended_itself$"`; record the log path here

## Phase 5: User Story 3 - everything else unchanged (Priority: P3)

**Goal**: Calls with a made job, the studio route and runs off Windows behave as before.

**Independent test**: `cli.factory_job_object_unchanged` and the area tests.

- [x] T012 (gate 32; g34d) [US3] Write mode `unchanged` in tests/cli/factory/test_factory_job_object.cpp: the same 10 cells without a seam; every cell replied, 10 `start` and 10 `request` lines, no record has category `job_object` (SC-004). Prints `factory_job_object: OK unchanged`.
- [x] T013 (gate 32; g34d) [US3] **(slot)** Run `ctest -R "^cli\.factory_job_object_unchanged$"` and the area tests `ctest -R "^(test_claude_cli_|cli\.factory|test_factory_cli_route)"`; record the log paths here

## Phase 6: Plants and polish

- [x] T014 (text: the patches are written, not run; g34d) Write the five plants as product patches (each a `git diff` of one change against this branch's tip) and name the test each must turn red:
  - `C:/GIT/MidiGenesis-tmp/spec-handover/planted-MG-4698-go-on-without-job.patch`: the old path (forget the job and go on) → `cli.factory_job_object_refused` red
  - `planted-MG-4698-refused-as-started.patch`: the refusal keeps `r.started = true` → `cli.factory_job_object_refused` red (reached model)
  - `planted-MG-4698-refused-after-write.patch`: the refusal comes after `p.write` and `closeWriteChannel` → `cli.factory_job_object_refused` red (the fake wrote a record)
  - `planted-MG-4698-ended-refused.patch`: no look for the ended program → `cli.factory_job_object_ended_itself` red
  - `planted-MG-4698-no-pause.patch`: the factory mapping line removed → `cli.factory_job_object_refused` red (not paused, cells 4-10 tried)
- [ ] T015 **(slot)** Run each plant with one union ctest of the three tests per plant (applied, built, run, reverted; after each revert `git hash-object` of each touched file equals `git rev-parse HEAD:<file>`, else `git checkout -- <file>`); record each plant's red tests and the log here
- [x] T016 (overtaken: the three branches are on main; text; g34d) Recheck the agreement: `git merge-tree --write-tree --name-only HEAD <branch>` against `feat/mg-4848-cli-loops-stop`, `feat/mg-4562-early-unsaved-stop` and `feat/mg-4749-cancel-stops-sends` at their tips; record each result here, and for any conflict in src/qt/claude_cli.cpp or src/ai/factory/factory_run.cpp write the resolution that keeps both sides (plan.md "Agreement with related branches")
  - Result (log C:/GIT/MidiGenesis-tmp/mg4698/merge-tree-2352.log, at 2de514bd22): MG-4749 (feat/mg-4749-cancel-stops-sends 8193beb3fe) merges clean. MG-4848 (68027c392b) and
    MG-4562 (ebfd82400e) conflict only in src/cli_ws/factory_host.cpp, in the list of fake variables passed to sends (MG-4848 adds
    FAKE_CLAUDE_WAIT_FOR, MG-4562 FAKE_CLAUDE_SEND_COUNT, FAKE_CLAUDE_SEND_HOLD and FAKE_CLAUDE_SEND_PAUSE, this branch
    FAKE_CLAUDE_REQUESTS): the resolution keeps every name of both sides. MG-4562 also conflicts in the generated
    tests/test-audit.tsv (renewed with the lists). src/qt/claude_cli.cpp and src/ai/factory/factory_run.cpp merge by
    themselves with both, and agree: MG-4848's cli.ended_now refusal comes before the start, this refusal after the start
    and before the request, MG-4562's transcript seam after the request.
- [x] T017 (text: converge.md; g34d) Converge: a table of FR-001..FR-007 and SC-001..SC-005 to the code line and the test assertion, by hand, in converge.md; name the existing MG-4047 tests that cover Enter and Esc on a paused run, and state that the two-program and kill-point edge cases rest on design (an unnamed job object per call; the record written before the send) with no test of their own (analysis G1, G2)

## Dependencies

T001 first. T002-T005 before the stories (T004 needs T003). Tests before code within each story: T006 before T007-T008;
T010 after T007; T012 any time after T001. Every **(slot)** task waits for the lead's slot. T014 after T007-T008;
T015 after T014 and the slot; T016 after T007-T008; T017 last.

## Parallel opportunities

- T002 (fake program) in parallel with T003-T005 (different files).
- T006, T010 and T012 are one file: in sequence.
- T008 (factory_run.cpp) in parallel with T007 (claude_cli.cpp).

## Implementation strategy

MVP is User Story 1 (T001-T009): it closes the money fault. User Story 2 keeps the honest error of a program that
crashes at once. User Story 3 and the plants prove nothing else moved.

## Phase 7: Convergence

- [x] T018 (text: the names stand in tests/test-audit.tsv; g34d) Renew the generated lists for the three new tests (tests/test-audit.tsv rows for cli.factory_job_object_refused, _ended_itself, _unchanged, through `cmake/regen_generated.cmake` with BUILD=OFF and the test-audit BLESS) in a separate last commit, after the slot build per plan: structure (missing)
