# Tasks: "Run offline" really runs (MG-4603)

**Tests**: required (FR-007, SC-001..SC-003), written first and seen red. Offscreen only (QT_QPA_PLATFORM=offscreen, with a timeout).
Boxes ticked by hand from the implementer's own logs.

## Phase 1: Setup

- [x] T001 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the answer stands in the task, read at f834d3941f) Read what reopen does with a task left in progress by a kill (session recovery under src/orchestration and the studio open
  path, src/gui/document.cpp:1617-1634); write the answer here; if it stays in progress for ever, add the recovery step of plan
  Design (interrupted offline task back to queued) as an added task, and whether the panel still offers the task (FR-004), or split it to a new id if it passes 3 h
  Answer (read at f834d3941f): reopen runs ws::recoverSession (src/gui/document.cpp:1617-1619, src/workspace/startup_recovery.cpp:172-186), which
  calls SessionService::recoverAfterRestart only for Active or Paused sessions; that moves a Running task with no dispatch intent (an
  offline launch marks none, src/orchestration/task_launch.cpp:107-111) to Interrupted (src/orchestration/session_service.cpp:564-571). A
  task in a session that is neither stays Running for ever. launchAssignedTask refuses Interrupted as orch.launch.state
  (task_launch.cpp:68-69). So T014 is needed in both parts: the recovery for the other session states, and the runner taking an
  Interrupted offline task back through the MG-370 resume move after the person's choice.

## Phase 2: Foundational

- [ ] T002 Test fixture in tests/gui/test_offline_choice_runs.cpp: the studio shell offscreen with a workspace song, a session task
  refused by a scripted provider (so the panel offers it), and a provider call counter

## Phase 3: User Story 1 - Choosing offline runs the task (P1)

- [ ] T003 [US1] Test: choosing offline on the offered task stores one candidate for it and lists it for review; the provider counter
  stays 0; see it red (FR-001, FR-002, SC-001, SC-002)
- [ ] T004 [US1] Test (child process): kill after the choice and before the store (the task is Running, task_launch.cpp:104-106);
  reopen through the studio's own Document open (src/gui/document.cpp:1617-1634) shows the task assigned to offline and not done;
  nothing ran on open; then one explicit action (the offline choice again, or resume) runs it and stores one candidate. Cover an Active
  session and a session not Active or Paused at the kill (FR-003, FR-004, SC-004)
- [ ] T014 [US1] Add the step T004 needs, from T001's answer: a task the offline runner left Running is moved on reopen to a state the
  person can run again with one action (never run by itself), also when its session is not Active or Paused; and the runner accepts an
  Interrupted offline task after the person's choice (through the MG-370 resume move, not a new state). Split to a new id if it passes
  3 h (plan Complexity Tracking)
  Open, one half done: the reopen step is built (src/workspace/startup_recovery.cpp recovers every session; test
  core.workspace_recovery_standalone checkRunningTaskInOtherSessions, green, and planted-4603-no-reopen-step.patch turns only it red,
  logs in MidiGenesis-tmp/group-logs/t1fin/t014-green.log and t014-plant.log). The runner half waits for T008 (no runner yet), and
  T004 is not written.
- [ ] T005 [US1] Test (child process): kill after the store; reopen shows the task done with one candidate; a second choice is refused
  as done (FR-003)
- [ ] T006 [US1] Test: an offline engine failure fails the task with its code and the panel shows it (FR-005); a pause-only offer runs
  nothing; a read-only song refuses; a second click while running is refused (spec Edge Cases)
- [ ] T007 [US1] Add the signal `offlineTaskChosen(session, taskKey)` to src/gui/offline_fallback_panel.h and emit it in
  src/gui/offline_fallback_panel.cpp after a successful choice whose offer had a task (keep `offlineChosen` as is)
- [ ] T008 [US1] Add src/gui/offline_task_runner.h/.cpp: build `LaunchRequest` {session, key}, a resolver returning null, and
  `LaunchWork` that runs the role's native offline engine on the base snapshot; run it off the window thread; post the outcome through
  the panel's `statusPosted` and refresh the panel
- [ ] T009 [US1] Connect the signal to the runner in src/gui/studio_shell.cpp beside the panel's setup (:1505-1521)
- [ ] T010 [US1] Panel text: keep today's sentences unless the owner has said yes to the proposed ones in spec Clarifications (FR-006);
  record which in the converge table

## Phase 4: Polish

- [ ] T011 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4603-unconnected.patch (the T009 connect removed): T003 turns red and no
  other test (SC-003). Also, each with its CTest log beside it: planted-4603-no-reopen-step.patch (T014's step left out; T004 red),
  planted-4603-provider-passed.patch (the runner's resolver returns the refused provider; T003's counter red),
  planted-4603-done-runs-again.patch (the runner skips the launch step's refusal of a done task; T005 red); never in the repository
- [ ] T012 Register tests/gui/test_offline_choice_runs.cpp beside the other tests/gui tests; run
  `ctest --preset agent-ninja-release -R "offline_choice_runs|offline_fallback|task_launch" -j 8` and the studio suite through the test
  token; tick from that log only
- [ ] T013 Confirm nothing of MG-1171..1183 and nothing of MG-2518's handoff dialog is touched; converge table

## Dependencies

T001 first; T002 before T003-T006; tests red before T007-T009 and T014; T010 any time after T007; T011 last.

## Parallel examples

T007 and T008 are different files; T003-T006 are cases in one file.

## Implementation strategy

MVP: T003, T005 with T007-T009. Then T004 with T014 (T001's recovery answer) and T006; T004/T014 are not optional, since without them a
kill loses the task.
